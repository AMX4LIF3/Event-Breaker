#include "game.hpp"
#include <chrono>
#include <math.h>

static float REFRESH_RATE = 60.0f;
Game::Game()
	: m_isRunning(false),
	camera({ 8.0f, 13.0f, -20.0f })
{
	// attempt initialization Run() depends on this flag
	m_isRunning = Initialize();

	// Note: probably Core should handle these stuff.
	DEVMODE devmode;
	devmode.dmSize = sizeof(DEVMODE);
	if (EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &devmode)) REFRESH_RATE = (float)devmode.dmDisplayFrequency;
	else MessageBoxA(NULL, "Failed to Capture monitor's refresh rate..\n", "Failed to Capture Monitor profile!", MB_OK | MB_ICONWARNING);
}

Game::~Game() { // do i really need this?
}

bool Game::Initialize() {
	core.LET_THERE_BE_DX11();
	SDL_SetRelativeMouseMode(SDL_TRUE);
	this->scene.SetUpBuffers(core);

	// compile vertex shader first because the blob will be flushed
	// i assume this is how its supposed to work and my implementation is not flawed.. yeah i think the answer is clear but fuck it
	MainShader.VSCompileFromFile(core, core.GetDevice(), "Renderer/Graphics/shaders/main.hlsl", "MainShader");

	core.m_device->CreateInputLayout(
		scene.MainShaderIE_desc, _countof(scene.MainShaderIE_desc), // life saver istg
		MainShader.GetBlob()->GetBufferPointer(),
		MainShader.GetBlob()->GetBufferSize(),
		MainShader.m_IL.GetAddressOf()
	);

	MainShader.PSCompileFromFile(core, core.GetDevice(), "Renderer/Graphics/shaders/main.hlsl", "MainShader");
	core.m_deviceCtx->IASetInputLayout(MainShader.m_IL.Get());

	colliderDebug.Init(core);


	// UI stuff
	ctx.Katana = &Katana;
	ctx.Arms = &Arms;
	ctx.scene = &scene;
	ctx.camera = &camera;
	ctx.showEBDevConsole = &this->showEventBreakerDevConsole;
	ctx.cryingHeadManager = &this->CryingHeadManager;
	

	this->Interface = std::make_unique<InterFace>(core.window, core);

	EParser.LoadScene(core, scene, "CryingHeadTest.mikscene");

//	this->Katana = std::make_unique<Entity>("Katana", scene.GetModel(core, "Assets/3D/viewModel/KatNoArm.glb", false), false);
	this->Katana = std::make_unique<Entity>("Katana", scene.GetModel(core, "Assets/3D/cube.glb", false), false);
	this->Katana->transf.rotation = { -1.0f, 6.4f, 5.35f };
	this->Katana->transf.position = { 0.13f, -100.15f, 0.4f };
	this->Katana->transf.scale = { 0.5f, 0.5f, 0.5f };
	this->Katana->material.Metallic = 0.8f;
	this->Katana->material.Roughness = 0.6f;

	this->Arms = std::make_unique<Entity>("Arms", scene.GetModel(core, "Assets/3D/viewModel/newNoKat.glb", false), false); // test.glb
	this->Arms->transf.rotation = { 0.5f, -0.2f, 9.0f };
	this->Arms->transf.position = { 0.1f, -0.6f, 0.15f };
	this->Arms->transf.scale = { 1.362f, 1.362f, 1.362f };
	this->Arms->material.IBLStrength = 0.35f;
	this->Arms->material.Metallic = 0.0f;
	this->Arms->material.Roughness = 1.0f;

	player = std::make_unique<Player>(this->scene, 2.5f);
	ctx.player = player.get();
	player.get()->transf.position = { 0.0f, 22.0f, -32.0f }; // 3.0, 7.0, -6.0
	player.get()->AddChildCamera(camera);
	player.get()->AddArmsViewModel(this->Arms);

	

//	EB::CryingHead::SpawnInstance(core, scene, *player.get());
	this->CryingHeadManager.SpawnInstance(core, scene, *player.get(), collisionHandler, {0, 30, -8});

	//texassemble cube - o mtn.dds table_mtn_posx.dds table_mtn_negx.dds table_mtn_posy.dds table_mtn_negy.dds table_mtn_posz.dds table_mtn_negz.dds
	// texassemble cube -stripmips -o drack_rad.dds drack_rad_posx.dds drack_rad_negx.dds drack_rad_posy.dds drack_rad_negy.dds drack_rad_posz.dds drack_rad_negz.dds
	// texconv mtn_irrad_uncompressed.dds -f BC6H_UF16 -m 1 -y -o .



	skybox = CubeMap::Create(core, L"Assets/2D/Cubemaps/Sunset/flo.dds", L"Assets/2D/Cubemaps/Sunset/drack_irrad.dds");
	scene.SetSkyBox(skybox.get());
	return true;
}

SDL_Event event;
const Uint8* KeyScan = SDL_GetKeyboardState(nullptr);
void Game::ProcessInput() {
	static float speed = 20.0f;
	ctx.Flyspeed = &speed;

	float flyspeed = speed * this->deltaTime;


	ImGuiIO& io = ImGui::GetIO();
	static bool relativeMouse = true;
	static bool ignoreUI = false;
	while (SDL_PollEvent(&event)) {
		Interface->ProcessEvent(event);

		if (event.type == SDL_QUIT) {
			std::cout << "AHRGRHGGHHEAHHR-\n";
			m_isRunning = false;
		}
		if (event.type == SDL_KEYDOWN) {
			//	if (event.key.keysym.scancode == SDL_SCANCODE_Q) m_isRunning = false;
			if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
				relativeMouse = !relativeMouse;
				SDL_SetRelativeMouseMode(relativeMouse ? SDL_TRUE : SDL_FALSE);
			}


			if (event.key.keysym.scancode == SDL_SCANCODE_I) ignoreUI = !ignoreUI;
			if (relativeMouse && event.key.keysym.scancode == SDL_SCANCODE_1) player.get()->RemoveChildCamera();
			if (relativeMouse && event.key.keysym.scancode == SDL_SCANCODE_2) player.get()->AddChildCamera(camera);
			if (event.key.keysym.scancode == SDL_SCANCODE_3) {
				player.get()->transf.position = { 0.0f, 22.0f, -32.0f };
				player.get()->velocity.y = 0.0f;
			}

			if (event.key.keysym.scancode == SDL_SCANCODE_P) {
				system("cls");
			}
			
			if (event.key.keysym.scancode == SDL_SCANCODE_GRAVE && event.key.keysym.mod & KMOD_CTRL) {
				this->showEventBreakerDevConsole = !this->showEventBreakerDevConsole;
			}

		}
	}

	//if (!player->mouseDisabled) {
		if (!ignoreUI && !io.WantCaptureMouse && relativeMouse) {
			io.WantCaptureMouse = false;
			int mouseX = 0, mouseY = 0;
			SDL_GetRelativeMouseState(&mouseX, &mouseY);
			static float sensitivity = 0.003f;
			ctx.sensitivity = &sensitivity;
			sensitivity = *ctx.sensitivity;

			if (mouseX != 0 || mouseY != 0) {
				camera.Rotate((float)mouseX * sensitivity, (float)mouseY * sensitivity);
			}

		}
		else if (ignoreUI) { // because UI stops the mouse i do this.
			io.WantCaptureMouse = false;
			int mouseX = 0, mouseY = 0;
			SDL_GetRelativeMouseState(&mouseX, &mouseY);
			static float sensitivity = 0.003f;
			ctx.sensitivity = &sensitivity;
			sensitivity = *ctx.sensitivity;
			//relativeMouse = true;

			if (mouseX != 0 || mouseY != 0) {
				camera.Rotate((float)mouseX * sensitivity, (float)mouseY * sensitivity);
			}
		}
//	}

}

float ClearColor[4] = { 0.0f, 0.0f, 0.1f, 1.0f };
void Game::Render() {
	core.m_deviceCtx->ClearRenderTargetView(core.m_rtv.Get(), ClearColor);
	core.ClearDepth();
	
	static bool colliderview = false;
	ctx.ColliderView = &colliderview;
	if (colliderview) {
		colliderDebug.Draw(
			core.m_deviceCtx.Get(), camera.GetViewProjection(),
			scene.GetEntities(), player.get(),
			MainShader, CryingHeadManager, MainShader.m_IL.Get(), 
			scene.GetGlobalBuffer().Get()
		);
	}


	scene.UpdateShadowMap(core, player.get());
	if (scene.Begin(core, camera, MainShader))
	{

		for (const auto& entity : this->scene.GetEntities()) {
			scene.Submit(core, entity.get(), entity->GetWorldMat());
		}
		
		scene.Submit(core, Katana.get(), this->KatanaMat);
		scene.Submit(core, Arms.get(), this->ArmsMat);

		skybox.get()->Draw(core, camera, MainShader, MainShader.m_IL.Get());

		scene.End(core, MainShader);
	}


	Interface->DrawEditor(ctx);
	core.m_swapChain->Present(core.vsync, 0);
}

float accumulator = 0.0f;
float fixedDt = 1.0f / 60.0f;

void Game::Update() {
	TickUpdate();
	XMMATRIX camRot = camera.GetRotationMatrix(false);
	XMVECTOR camRight = camRot.r[0];
	XMVECTOR camForward = camRot.r[2];
	player.get()->HandleInput(this->collisionHandler, deltaTime, *ctx.Flyspeed, event, KeyScan, camForward, camRight);
	player.get()->Update(this->collisionHandler, deltaTime);

	
	std::vector<Entity*> scene_no_cryingHeads;
	for (const auto& entity : scene.GetEntities()) {
		entity->Update(this->ctx.dt);
		entity->GetModel()->Update(deltaTime);

		if (entity->Name.find("CryingHead_#", 0) == std::string::npos) scene_no_cryingHeads.push_back(entity.get());
		else continue;
	}

	accumulator += deltaTime;
	while (accumulator >= fixedDt) {
		collisionHandler.ResolvePlayer(*player.get(), scene.GetCollidableEntities(), fixedDt);
		for (auto& inst : CryingHeadManager.GetActiveInstances()) {
			if (inst.EntityInstance == nullptr) continue;

			collisionHandler.ResolveEntities(*inst.EntityInstance, scene_no_cryingHeads, inst.velocity, inst.grounded, fixedDt);
		}

		accumulator -= fixedDt;
	}

	camera.UpdateViewMatrix();
	int mouseX = 0, mouseY = 0;
	SDL_GetRelativeMouseState(&mouseX, &mouseY);

	player.get()->PositionViewModel(Katana.get(), this->KatanaMat, &this->camera, this->deltaTime);
	player.get()->PositionViewModel(Arms.get(), this->ArmsMat, &this->camera, this->deltaTime);
}

void Game::TickUpdate() {
	auto currentFrameTime = std::chrono::steady_clock::now();
	std::chrono::duration<float> duration = currentFrameTime - this->lastframeTime;
	this->deltaTime = duration.count();
	lastframeTime = currentFrameTime;

	// cap incase of lag spikes 
	if (this->deltaTime > 0.1f) this->deltaTime = 0.1f;

	this->ctx.dt = this->deltaTime;
}


void Game::Run() {
	while (m_isRunning) {
		ProcessInput();
		Update();
		Render();
	}
}
