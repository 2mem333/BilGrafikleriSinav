//
//	***** DX12 Box to Box Intersection Test [Templete] *****
//
//	USAGE :
//			Press 'P' to Pause/Animate the Light
//			Press 'R' to alternate Rendering Mode (WireFrame/Phong)
//			Animate 1st Cube with "W, A, S, D, Z, X", 
//			Animate 2nd Cube with "I, J, K, L, N, M",  
//			Use Right Mouse to Zoom In/Out
//			Use Left Mouse to Look Around

#include <windows.h>
#include <WindowsX.h>
#include <d3d12.h>
#include "d3dx12.h"
#include <dxgi1_4.h>
#include <D3Dcompiler.h>
#include <DirectXMath.h>
#include <string>
#include <wrl.h>
#include "resource.h"
#include <vector>
#include <string>
#include <sstream>

#include <fstream>
using namespace std;

using namespace DirectX;
using Microsoft::WRL::ComPtr;

//YENİ
vector<XMFLOAT3> POINTS_INSIDE;
//BİTİŞ

struct Vertex
{
	XMFLOAT3 position;
	XMFLOAT3 normal;
	XMFLOAT2 texture;
};

struct SceneConstantBuffer
{
	XMMATRIX mWorld;
	XMMATRIX mView;
	XMMATRIX mProjection;
	XMFLOAT4 mLightPos;
	XMFLOAT4 mLightColor;
	XMFLOAT4 mEyePos;
	XMFLOAT4 mMeshColor;
};

typedef struct
{
	float x, y, z;
} VertexType;

typedef struct
{
	int vIndex1, vIndex2, vIndex3;
	int tIndex1, tIndex2, tIndex3;
	int nIndex1, nIndex2, nIndex3;
} FaceType;

XMMATRIX g_World;
XMMATRIX g_View;
XMMATRIX g_Projection;

HINSTANCE m_hinst			= NULL;
HWND m_hwnd					= NULL;
UINT m_width				= 1600;
UINT m_height				= 900;
UINT m_rtvDescriptorSize	= 0;
bool m_useWarpDevice		= false;	// Adapter info.
float rotation				= 0.0;
const UINT FrameCount		= 2;

float translation			= 0.2;

XMFLOAT4 Translation1		= { 0.0f, 0.0f, 0.0f, 0.0f };
XMFLOAT4 Translation2		= { 0.0f, 0.0f, 0.0f, 0.0f };

float Pi					= 3.1415926535f;

int vertexCount_Box1 = 0;
int vertexCount_Box2 = 0;

bool pauseLight = false;
bool renderWireFrame = false;

// Pipeline objects.
D3D12_VIEWPORT						m_viewport;
D3D12_RECT							m_scissorRect;
ComPtr<IDXGISwapChain3>				m_swapChain;
ComPtr<ID3D12Device>				m_device;
ComPtr<ID3D12Resource>				m_renderTargets[FrameCount];
ComPtr<ID3D12CommandAllocator>		m_commandAllocator;
ComPtr<ID3D12CommandQueue>			m_commandQueue;
ComPtr<ID3D12RootSignature>			m_rootSignature;
ComPtr<ID3D12DescriptorHeap>		m_rtvHeap;
ComPtr<ID3D12DescriptorHeap>		m_descriptorHeap;

ComPtr<ID3D12PipelineState>			m_pipelineState_Default;
ComPtr<ID3D12PipelineState>			m_pipelineState_Phong;
ComPtr<ID3D12PipelineState>			m_pipelineState_WireFrame;
ComPtr<ID3D12GraphicsCommandList>	m_commandList;

// Depth/Stencil
ComPtr<ID3D12DescriptorHeap>		m_dsvHeap;
ComPtr<ID3D12Resource>				m_depthStencil;

//YENİ
vector<Vertex> intersected_Vertices;
vector<Vertex> intersected_Faces;
ComPtr<ID3D12Resource> m_vertexBuffer_Intersections;
D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView_Intersections;
BYTE* m_MappedData_for_m_vertexBufferView_Intersections = nullptr;
//BİTİŞ

Vertex* vertices_Model_Box1;
Vertex* vertices_Model_Box2;

Vertex* vertices_Model_Box1_Temp;
Vertex* vertices_Model_Box2_Temp;

DWORD Indices_Box1[36];
DWORD Indices_Box2[36];

XMMATRIX mTranslation_1; // World Matrix of Cube 1
XMMATRIX mTranslation_2; // World Matrix of Cube 2

ComPtr<ID3D12Resource>				m_vertexBuffer_Cube_1;
D3D12_VERTEX_BUFFER_VIEW			m_vertexBufferView_Cube_1;
BYTE* m_MappedData_for_m_vertexBufferView_Cube_1 = nullptr;
ComPtr<ID3D12Resource>				m_indexBuffer_Cube_1;
D3D12_INDEX_BUFFER_VIEW				m_indexBufferView_Cube_1;

ComPtr<ID3D12Resource>				m_vertexBuffer_Cube_2;
D3D12_VERTEX_BUFFER_VIEW			m_vertexBufferView_Cube_2;
BYTE* m_MappedData_for_m_vertexBufferView_Cube_2 = nullptr;
ComPtr<ID3D12Resource>				m_indexBuffer_Cube2;
D3D12_INDEX_BUFFER_VIEW				m_indexBufferView_Cube2;

ComPtr<ID3D12Resource>				m_vertexBuffer_Ground;
D3D12_VERTEX_BUFFER_VIEW			m_vertexBufferView_Ground;

ComPtr<ID3D12Resource>				m_constantBuffer;
SceneConstantBuffer					m_constantBufferData;
UINT8*								m_pCbvDataBegin = NULL;

// Synchronization objects.
UINT								m_frameIndex;
HANDLE								m_fenceEvent;
ComPtr<ID3D12Fence>					m_fence;
UINT64								m_fenceValue;

float mTheta	= 1.5f*XM_PI;
float mPhi		= XM_PIDIV4;
float mRadius	= 100.0f;
POINT mLastMousePos;


void	OnInit();
void	OnUpdate();
void	OnRender();
void	OnDestroy();
void	WaitForPreviousFrame();

void	ThrowIfFailed(HRESULT hr);
void	GetHardwareAdapter(IDXGIFactory2* pFactory, IDXGIAdapter1** ppAdapter);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
HRESULT InitWindow(HINSTANCE hInstance, int nCmdShow);

Vertex* Obj_Loader(char* filename, int* verticesCount, DWORD(&Indices)[36]);

void	OnMouseDown(WPARAM btnState, int x, int y);
void	OnMouseUp(WPARAM btnState, int x, int y);
void	OnMouseMove(WPARAM btnState, int x, int y);
float	Clamp(float x, float low, float high);

XMFLOAT3	Cross(XMFLOAT3 V0, XMFLOAT3 V1);
float		Dot(XMFLOAT3 V0, XMFLOAT3 V1);
float		Distance(XMFLOAT3 V0, XMFLOAT3 V1);
XMFLOAT3	fXMFLOAT3(float f, XMFLOAT3 V);
XMFLOAT3	Subtract(XMFLOAT3 V0, XMFLOAT3 V1);
XMFLOAT3	Sum(XMFLOAT3 V0, XMFLOAT3 V1);
XMFLOAT3	Div(float f, XMFLOAT3 V1);
XMFLOAT3	Mul(float f, XMFLOAT3 V1);
XMFLOAT3	Normalize(XMFLOAT3 V0);
float		Length(XMFLOAT3 V0);
void		BOX_2_BOX_INTERSECTION_TEST(Vertex* Vertices_Box1, Vertex* Vertices_Box2);
void		FIND_MIN_MAX_VERTICES_GENERATE_TRIANGLES();
XMFLOAT3	FIND_V0(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V1(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V2(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V3(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V4(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V5(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V6(vector<XMFLOAT3> vertexLIST);
XMFLOAT3	FIND_V7(vector<XMFLOAT3> vertexLIST);


void OnInit()
{
	#if defined(_DEBUG)
		// Enable the D3D12 debug layer.
		{
			ComPtr<ID3D12Debug> debugController;
			if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
			{
				debugController->EnableDebugLayer();
			}
		}
	#endif

	ComPtr<IDXGIFactory4> factory;
	ThrowIfFailed(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));

	if (m_useWarpDevice)
	{
		ComPtr<IDXGIAdapter> warpAdapter;
		ThrowIfFailed(factory->EnumWarpAdapter(IID_PPV_ARGS(&warpAdapter)));
		ThrowIfFailed(D3D12CreateDevice(warpAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device) ));
	}
	else
	{
		ComPtr<IDXGIAdapter1> hardwareAdapter;
		GetHardwareAdapter(factory.Get(), &hardwareAdapter);

		ThrowIfFailed(D3D12CreateDevice(hardwareAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device) ));
	}

	// Describe and create the command queue.
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

	ThrowIfFailed(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_commandQueue)));

	// Describe and create the swap chain.
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc		= {};
	swapChainDesc.BufferCount				= FrameCount;
	swapChainDesc.Width						= m_width;
	swapChainDesc.Height					= m_height;
	swapChainDesc.Format					= DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.BufferUsage				= DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.SwapEffect				= DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.SampleDesc.Count			= 1;

	ComPtr<IDXGISwapChain1> swapChain;
	ThrowIfFailed(factory->CreateSwapChainForHwnd( m_commandQueue.Get(), m_hwnd, &swapChainDesc, nullptr, nullptr, &swapChain ));

	// This sample does not support fullscreen transitions.
	ThrowIfFailed(factory->MakeWindowAssociation(m_hwnd, DXGI_MWA_NO_ALT_ENTER));

	ThrowIfFailed(swapChain.As(&m_swapChain));
	m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();

	// Create descriptor heaps.
	{
		// Describe and create a render target view (RTV) descriptor heap.
		D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc	= {};
		rtvHeapDesc.NumDescriptors				= FrameCount;
		rtvHeapDesc.Type						= D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		rtvHeapDesc.Flags						= D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		ThrowIfFailed(m_device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_rtvHeap)));

		m_rtvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

		// Describe and create a depth stencil view (DSV) descriptor heap.
		D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc	= {};
		dsvHeapDesc.NumDescriptors				= 1;
		dsvHeapDesc.Type						= D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		dsvHeapDesc.Flags						= D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		ThrowIfFailed(m_device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&m_dsvHeap)));

		// Create the SRV heap.
		D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc	= {};
		srvHeapDesc.NumDescriptors				= 1;
		srvHeapDesc.Flags						= D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		srvHeapDesc.Type						= D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;

		ThrowIfFailed(m_device->CreateDescriptorHeap(&srvHeapDesc, IID_PPV_ARGS(&m_descriptorHeap)));
	}

	// Create frame resources.
	{
		CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart());

		// Create a RTV for each frame.
		for (UINT n = 0; n < FrameCount; n++)
		{
			ThrowIfFailed(m_swapChain->GetBuffer(n, IID_PPV_ARGS(&m_renderTargets[n])));
			m_device->CreateRenderTargetView(m_renderTargets[n].Get(), nullptr, rtvHandle);
			rtvHandle.Offset(1, m_rtvDescriptorSize);
		}
	}

	ThrowIfFailed(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocator)));

	// Create the command list.
	ThrowIfFailed(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_commandAllocator.Get(), m_pipelineState_Phong.Get(), IID_PPV_ARGS(&m_commandList)));

	// Create synchronization objects and wait until assets have been uploaded to the GPU.
	{
		ThrowIfFailed(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)));
		m_fenceValue = 1;

		// Create an event handle to use for frame synchronization.
		m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		if (m_fenceEvent == nullptr)
		{
			ThrowIfFailed(HRESULT_FROM_WIN32(GetLastError()));
		}

		// Wait for the command list to execute; we are reusing the same command 
		// list in our main loop but for now, we just want to wait for setup to 
		// complete before continuing.
		WaitForPreviousFrame();
	}

	// Graphics root signature.
	{
		D3D12_FEATURE_DATA_ROOT_SIGNATURE featureData = {};

		// This is the highest version the sample supports. If CheckFeatureSupport succeeds, the HighestVersion returned will not be greater than this.
		featureData.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_1;

		if (FAILED(m_device->CheckFeatureSupport(D3D12_FEATURE_ROOT_SIGNATURE, &featureData, sizeof(featureData))))
		{
			featureData.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_0;
		}

		CD3DX12_DESCRIPTOR_RANGE1 range(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC);

		CD3DX12_ROOT_PARAMETER1 rootParameters[2];
		rootParameters[0].InitAsConstantBufferView(0, 0, D3D12_ROOT_DESCRIPTOR_FLAG_DATA_STATIC, D3D12_SHADER_VISIBILITY_ALL);
		rootParameters[1].InitAsDescriptorTable(1, &range, D3D12_SHADER_VISIBILITY_PIXEL);

		// create a static sampler
		D3D12_STATIC_SAMPLER_DESC sampler	= {};
		sampler.Filter						= D3D12_FILTER_MIN_MAG_MIP_POINT;
		sampler.AddressU					= D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.AddressV					= D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.AddressW					= D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.MipLODBias					= 0;
		sampler.MaxAnisotropy				= 0;
		sampler.ComparisonFunc				= D3D12_COMPARISON_FUNC_NEVER;
		sampler.BorderColor					= D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
		sampler.MinLOD						= 0.0f;
		sampler.MaxLOD						= D3D12_FLOAT32_MAX;
		sampler.ShaderRegister				= 0;
		sampler.RegisterSpace				= 0;
		sampler.ShaderVisibility			= D3D12_SHADER_VISIBILITY_PIXEL;

		CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC rootSignatureDesc;
		rootSignatureDesc.Init_1_1(_countof(rootParameters), rootParameters, 1, &sampler, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

		ComPtr<ID3DBlob> signature;
		ComPtr<ID3DBlob> error;
		ThrowIfFailed(D3DX12SerializeVersionedRootSignature(&rootSignatureDesc, featureData.HighestVersion, &signature, &error));
		ThrowIfFailed(m_device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature)));
	}

	// Create the pipeline state, which includes compiling and loading shaders.
	{
		ComPtr<ID3DBlob> vertexShader;
		ComPtr<ID3DBlob> pixelShader_Phong;
		ComPtr<ID3DBlob> pixelShader_Solid;

#if defined(_DEBUG)
		// Enable better shader debugging with the graphics debugging tools.
		UINT compileFlags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
		UINT compileFlags = 0;
#endif

		ThrowIfFailed(D3DCompileFromFile(L"shaders.hlsl", nullptr, nullptr, "VSMain",      "vs_5_0", compileFlags, 0, &vertexShader,         nullptr));
		ThrowIfFailed(D3DCompileFromFile(L"shaders.hlsl", nullptr, nullptr, "PS_Phong",    "ps_5_0", compileFlags, 0, &pixelShader_Phong,    nullptr));
		ThrowIfFailed(D3DCompileFromFile(L"shaders.hlsl", nullptr, nullptr, "PS_Solid",    "ps_5_0", compileFlags, 0, &pixelShader_Solid,    nullptr));

		// Define the vertex input layout.
		D3D12_INPUT_ELEMENT_DESC inputElementDescs[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 24,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
		};

		// Describe and create the graphics pipeline state object (PSO).
		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc_Default			= {};
		psoDesc_Default.InputLayout									= { inputElementDescs, _countof(inputElementDescs) };
		psoDesc_Default.pRootSignature								= m_rootSignature.Get();
		psoDesc_Default.VS											= CD3DX12_SHADER_BYTECODE(vertexShader.Get());
		psoDesc_Default.RasterizerState								= CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
		psoDesc_Default.BlendState									= CD3DX12_BLEND_DESC(D3D12_DEFAULT);
		psoDesc_Default.DepthStencilState							= CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
		psoDesc_Default.SampleMask									= UINT_MAX;
		psoDesc_Default.PrimitiveTopologyType						= D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		psoDesc_Default.NumRenderTargets							= 1;
		psoDesc_Default.RTVFormats[0]								= DXGI_FORMAT_R8G8B8A8_UNORM;
		psoDesc_Default.DSVFormat									= DXGI_FORMAT_D32_FLOAT;
		psoDesc_Default.SampleDesc.Count							= 1;
		psoDesc_Default.RasterizerState.CullMode					= D3D12_CULL_MODE_BACK;		// D3D12_CULL_MODE_BACK 
		ThrowIfFailed(m_device->CreateGraphicsPipelineState(&psoDesc_Default, IID_PPV_ARGS(&m_pipelineState_Default)));

		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc_Phong			= psoDesc_Default;
		psoDesc_Phong.PS											= CD3DX12_SHADER_BYTECODE(pixelShader_Phong.Get());
		ThrowIfFailed(m_device->CreateGraphicsPipelineState(&psoDesc_Phong, IID_PPV_ARGS(&m_pipelineState_Phong)));

		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc_WireFrame = psoDesc_Default;
		psoDesc_WireFrame.PS = CD3DX12_SHADER_BYTECODE(pixelShader_Phong.Get());
		psoDesc_WireFrame.RasterizerState.FillMode = D3D12_FILL_MODE_WIREFRAME;
		ThrowIfFailed(m_device->CreateGraphicsPipelineState(&psoDesc_WireFrame, IID_PPV_ARGS(&m_pipelineState_WireFrame)));

	}

	// Create the depth stencil view.
	{
		D3D12_RESOURCE_DESC depthStencilDesc;
		depthStencilDesc.Dimension			= D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		depthStencilDesc.Alignment			= 0;
		depthStencilDesc.Width				= 1600;
		depthStencilDesc.Height				= 900;
		depthStencilDesc.DepthOrArraySize	= 1;
		depthStencilDesc.MipLevels			= 1;
		depthStencilDesc.Format				= DXGI_FORMAT_R24G8_TYPELESS;
		depthStencilDesc.SampleDesc.Count	= 1;
		depthStencilDesc.SampleDesc.Quality = 0;
		depthStencilDesc.Layout				= D3D12_TEXTURE_LAYOUT_UNKNOWN;
		depthStencilDesc.Flags				= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

		D3D12_CLEAR_VALUE optClear;
		optClear.Format					= DXGI_FORMAT_D24_UNORM_S8_UINT;
		optClear.DepthStencil.Depth		= 1.0f;
		optClear.DepthStencil.Stencil	= 0;
		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE, &depthStencilDesc, D3D12_RESOURCE_STATE_COMMON, &optClear, IID_PPV_ARGS(m_depthStencil.GetAddressOf())));

		// Create descriptor to mip level 0 of entire resource using the format of the resource.
		D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc;
		dsvDesc.Flags				= D3D12_DSV_FLAG_NONE;
		dsvDesc.ViewDimension		= D3D12_DSV_DIMENSION_TEXTURE2D;
		dsvDesc.Format				= DXGI_FORMAT_D24_UNORM_S8_UINT;
		dsvDesc.Texture2D.MipSlice	= 0;
		m_device->CreateDepthStencilView(m_depthStencil.Get(), &dsvDesc, m_dsvHeap->GetCPUDescriptorHandleForHeapStart());
	}

	// Create the vertex buffer for MAYA Model _Cube_1.
	{	
		vertices_Model_Box1 = Obj_Loader((char*)"Media/Box1.obj", &vertexCount_Box1, Indices_Box1);

		vertices_Model_Box1_Temp = new Vertex[8];
		vertices_Model_Box1_Temp[0] = vertices_Model_Box1[0];
		vertices_Model_Box1_Temp[1] = vertices_Model_Box1[1];
		vertices_Model_Box1_Temp[2] = vertices_Model_Box1[2];
		vertices_Model_Box1_Temp[3] = vertices_Model_Box1[3];
		vertices_Model_Box1_Temp[4] = vertices_Model_Box1[4];
		vertices_Model_Box1_Temp[5] = vertices_Model_Box1[5];
		vertices_Model_Box1_Temp[6] = vertices_Model_Box1[6];
		vertices_Model_Box1_Temp[7] = vertices_Model_Box1[7];

		const UINT vertexBufferSize = vertexCount_Box1 * sizeof(Vertex);

		ThrowIfFailed(m_device->CreateCommittedResource( &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),	D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_vertexBuffer_Cube_1)));

		ID3D12Resource* m_vertexBufferUploadHeap;
		ThrowIfFailed(m_device->CreateCommittedResource( &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,IID_PPV_ARGS(&m_vertexBufferUploadHeap)));
	
		D3D12_SUBRESOURCE_DATA vertexData = {};
		vertexData.pData		= &vertices_Model_Box1[0];
		vertexData.RowPitch		= vertexBufferSize;
		vertexData.SlicePitch	= vertexBufferSize;

		UpdateSubresources<1>(m_commandList.Get(), m_vertexBuffer_Cube_1.Get(), m_vertexBufferUploadHeap, 0, 0, 1, &vertexData);
		m_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(m_vertexBuffer_Cube_1.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER));

		// Initialize the vertex buffer view.
		m_vertexBufferView_Cube_1.BufferLocation = m_vertexBufferUploadHeap->GetGPUVirtualAddress();
		m_vertexBufferView_Cube_1.StrideInBytes  = sizeof(Vertex);
		m_vertexBufferView_Cube_1.SizeInBytes    = vertexBufferSize;

		m_vertexBufferUploadHeap->Map(0, nullptr, reinterpret_cast<void**>(&m_MappedData_for_m_vertexBufferView_Cube_1));
	}

	// Create the index buffer for MAYA Model _Cube_1.
	{
		int IndexBufferSize = sizeof(Indices_Box1);

		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(IndexBufferSize), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_indexBuffer_Cube_1)));

		// Copy the indices to the index buffer.
		UINT8* pIndexDataBegin;
		CD3DX12_RANGE readRange(0, 0);		// We do not intend to read from this resource on the CPU.
		ThrowIfFailed(m_indexBuffer_Cube_1->Map(0, &readRange, reinterpret_cast<void**>(&pIndexDataBegin)));
		memcpy(pIndexDataBegin, Indices_Box1, sizeof(Indices_Box1));
		m_indexBuffer_Cube_1->Unmap(0, nullptr);

		// Describe the index buffer view.
		m_indexBufferView_Cube_1.BufferLocation	= m_indexBuffer_Cube_1->GetGPUVirtualAddress();
		m_indexBufferView_Cube_1.Format			= DXGI_FORMAT_R32_UINT;
		m_indexBufferView_Cube_1.SizeInBytes	= IndexBufferSize;
	}


	// Create the vertex buffer for MAYA Model _Cube_2.
	{	
		// Read .obj file and fill vertex buffer _Cube_2 
		vertices_Model_Box2 = Obj_Loader((char*)"Media/Box2.obj", &vertexCount_Box2, Indices_Box2);

		vertices_Model_Box2_Temp = new Vertex[8];
		vertices_Model_Box2_Temp[0] = vertices_Model_Box2[0];
		vertices_Model_Box2_Temp[1] = vertices_Model_Box2[1];
		vertices_Model_Box2_Temp[2] = vertices_Model_Box2[2];
		vertices_Model_Box2_Temp[3] = vertices_Model_Box2[3];
		vertices_Model_Box2_Temp[4] = vertices_Model_Box2[4];
		vertices_Model_Box2_Temp[5] = vertices_Model_Box2[5];
		vertices_Model_Box2_Temp[6] = vertices_Model_Box2[6];
		vertices_Model_Box2_Temp[7] = vertices_Model_Box2[7];

		const UINT vertexBufferSize = vertexCount_Box2 * sizeof(Vertex);

		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_vertexBuffer_Cube_2)));

		ID3D12Resource* m_vertexBufferUploadHeap;
		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE,	&CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_vertexBufferUploadHeap)));
	
		D3D12_SUBRESOURCE_DATA vertexData = {};
		vertexData.pData		= &vertices_Model_Box2[0];
		vertexData.RowPitch		= vertexBufferSize;
		vertexData.SlicePitch	= vertexBufferSize;

		UpdateSubresources<1>(m_commandList.Get(), m_vertexBuffer_Cube_2.Get(), m_vertexBufferUploadHeap, 0, 0, 1, &vertexData);
		m_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(m_vertexBuffer_Cube_2.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER));

		// Initialize the vertex buffer view.
		m_vertexBufferView_Cube_2.BufferLocation = m_vertexBufferUploadHeap->GetGPUVirtualAddress();
		m_vertexBufferView_Cube_2.StrideInBytes  = sizeof(Vertex);
		m_vertexBufferView_Cube_2.SizeInBytes    = vertexBufferSize;

		m_vertexBufferUploadHeap->Map(0, nullptr, reinterpret_cast<void**>(&m_MappedData_for_m_vertexBufferView_Cube_2));
	}

	// Create the index buffer for MAYA Model _Cube_2.
	{
		int IndexBufferSize = sizeof(Indices_Box2);

		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(IndexBufferSize), D3D12_RESOURCE_STATE_GENERIC_READ,	nullptr, IID_PPV_ARGS(&m_indexBuffer_Cube2)));

		// Copy the indices to the index buffer.
		UINT8* pIndexDataBegin;
		CD3DX12_RANGE readRange(0, 0);		// We do not intend to read from this resource on the CPU.
		ThrowIfFailed(m_indexBuffer_Cube2->Map(0, &readRange, reinterpret_cast<void**>(&pIndexDataBegin)));
		memcpy(pIndexDataBegin, Indices_Box2, sizeof(Indices_Box2));
		m_indexBuffer_Cube2->Unmap(0, nullptr);

		// Describe the index buffer view.
		m_indexBufferView_Cube2.BufferLocation	= m_indexBuffer_Cube2->GetGPUVirtualAddress();
		m_indexBufferView_Cube2.Format			= DXGI_FORMAT_R32_UINT;
		m_indexBufferView_Cube2.SizeInBytes		= IndexBufferSize;
	}

	//////////////////////////////////////////////////////////////////////////////////////////////

	// Create the vertex buffer for Ground.
	{
		Vertex triangleVertices[] =
		{
			// 0 - Ground
			{ XMFLOAT3(  48.0, 0.0,  48.0 ), XMFLOAT3( 0.0,  1.0f,  0.0 ), XMFLOAT2( 0.0, 0.0 ) },
			{ XMFLOAT3(  48.0, 0.0, -48.0 ), XMFLOAT3( 0.0,  1.0f,  0.0 ), XMFLOAT2( 0.0, 0.0 ) },
			{ XMFLOAT3( -48.0, 0.0, -48.0 ), XMFLOAT3( 0.0,  1.0f,  0.0 ), XMFLOAT2( 0.0, 0.0 ) },

			{ XMFLOAT3( -48.0, 0.0,  48.0 ), XMFLOAT3( 0.0,  1.0f,  0.0 ), XMFLOAT2( 0.0, 0.0 ) },
			{ XMFLOAT3(  48.0, 0.0,  48.0 ), XMFLOAT3( 0.0,  1.0f,  0.0 ), XMFLOAT2( 0.0, 0.0 ) },
			{ XMFLOAT3( -48.0, 0.0, -48.0 ), XMFLOAT3( 0.0,  1.0f,  0.0 ), XMFLOAT2( 0.0, 0.0 ) },
		};

		const UINT vertexBufferSize = sizeof(triangleVertices);

		// Note: using upload heaps to transfer static data like vert buffers is not recommended. Every time the GPU needs it, the upload heap will be marshalled over. 
		// Please read up on Default Heap usage. An upload heap is used here for code simplicity and because there are very few verts to actually transfer.
		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_vertexBuffer_Ground)));

		// Copy the triangle data to the vertex buffer.
		UINT8* pVertexDataBegin;
		CD3DX12_RANGE readRange(0, 0);		// We do not intend to read from this resource on the CPU.
		ThrowIfFailed(m_vertexBuffer_Ground->Map(0, &readRange, reinterpret_cast<void**>(&pVertexDataBegin)));
		memcpy(pVertexDataBegin, triangleVertices, sizeof(triangleVertices));
		m_vertexBuffer_Ground->Unmap(0, nullptr);

		// Initialize the vertex buffer view.
		m_vertexBufferView_Ground.BufferLocation = m_vertexBuffer_Ground->GetGPUVirtualAddress();
		m_vertexBufferView_Ground.StrideInBytes  = sizeof(Vertex);
		m_vertexBufferView_Ground.SizeInBytes    = vertexBufferSize;
	}

	//YENİ
	// Create the Vertex Buffer for BOX TO BOX INTERSECTIONS
	{
		const UINT VertexDataSize = 36 * sizeof(Vertex);
		Vertex V; V.position = XMFLOAT3(0, 0, 0);
		for (int i = 0; i < 36; i++)
		{
			intersected_Faces.push_back(V);
		}

		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE,
			&CD3DX12_RESOURCE_DESC::Buffer(VertexDataSize), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_vertexBuffer_Intersections)));

		ID3D12Resource* m_vertexBufferUploadHeap;
		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE,
			&CD3DX12_RESOURCE_DESC::Buffer(VertexDataSize), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_vertexBufferUploadHeap)));

		D3D12_SUBRESOURCE_DATA vertexData = {};
		vertexData.pData = &intersected_Faces[0];
		vertexData.RowPitch = VertexDataSize;
		vertexData.SlicePitch = VertexDataSize;

		UpdateSubresources<1>(m_commandList.Get(), m_vertexBuffer_Intersections.Get(), m_vertexBufferUploadHeap, 0, 0, 1, &vertexData);
		m_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(m_vertexBuffer_Intersections.Get(),
			D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER));

		// Initialize the vertex buffer view
		m_vertexBufferView_Intersections.BufferLocation = m_vertexBufferUploadHeap->GetGPUVirtualAddress();
		m_vertexBufferView_Intersections.StrideInBytes = sizeof(Vertex);
		m_vertexBufferView_Intersections.SizeInBytes = VertexDataSize;

		m_vertexBufferUploadHeap->Map(0, nullptr, reinterpret_cast<void**>(&m_MappedData_for_m_vertexBufferView_Intersections));
	}
	//BİTİŞ
	
	// Now we execute the command list to upload the initial assets
	m_commandList->Close();
	ID3D12CommandList* ppCommandLists[] = { m_commandList.Get() };
	m_commandQueue->ExecuteCommandLists(_countof(ppCommandLists), ppCommandLists);

	// Create the constant buffer.
	{
		ThrowIfFailed(m_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE, &CD3DX12_RESOURCE_DESC::Buffer(1024 * 64), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_constantBuffer)));

		ZeroMemory(&m_constantBufferData, sizeof(m_constantBufferData));
		CD3DX12_RANGE readRange(0, 0);
		ThrowIfFailed(m_constantBuffer->Map(0, &readRange, reinterpret_cast<void**>(&m_pCbvDataBegin)));
	}

	m_viewport.Width		= static_cast<float>(m_width);
	m_viewport.Height		= static_cast<float>(m_height);
	m_viewport.MaxDepth		= 1.0f;

	m_scissorRect.right		= static_cast<float>(m_width);
	m_scissorRect.bottom	= static_cast<float>(m_height);

	// Initialize the view matrix
	XMVECTOR Eye = XMVectorSet(0.0, 20.0, -30.0, 0.0);
	XMVECTOR At  = XMVectorSet(0.0, 0.0,   1.0, 0.0);
	XMVECTOR Up  = XMVectorSet(0.0, 1.0,   0.0, 0.0);
	g_View = XMMatrixLookAtLH(Eye, At, Up);

	// Initialize the projection matrix
	g_Projection = XMMatrixPerspectiveFovLH(XM_PIDIV4, 1600 / (FLOAT)900, 0.01f, 1000.0f);

	m_constantBufferData.mWorld			= XMMatrixTranspose(XMMatrixIdentity());
	m_constantBufferData.mView			= XMMatrixTranspose(g_View);
	m_constantBufferData.mProjection	= XMMatrixTranspose(g_Projection);
}


// Update frame-based values.
void OnUpdate()
{
	// Convert spherical to cartesian coordinates.
	float x = mRadius * sinf(mPhi) * cosf(mTheta);
	float z = mRadius * sinf(mPhi) * sinf(mTheta);
	float y = mRadius * cosf(mPhi);

	// Build the view matrix and update contant buffer.
	XMVECTOR pos	= XMVectorSet(x, y, z, 1.0f);
	XMVECTOR target = XMVectorZero();
	XMVECTOR up		= XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
	XMMATRIX view	= XMMatrixLookAtLH(pos, target, up);
	m_constantBufferData.mView = XMMatrixTranspose(view);
	m_constantBufferData.mEyePos = XMFLOAT4(x, y, z, 0);


	// Constant Buffer Settings for Light Source
	if(!pauseLight) rotation += 0.01;
	XMMATRIX mRotate		= XMMatrixRotationY(rotation);
	XMMATRIX mTranslate		= XMMatrixTranslation(-30.0f, 60.0f, 0.0f);

	XMVECTOR xmvLightPos	= XMVectorSet(0, 0, 0, 0);
	xmvLightPos				= XMVector3Transform(xmvLightPos, mTranslate);
	xmvLightPos				= XMVector3Transform(xmvLightPos, mRotate);
	XMStoreFloat4(&m_constantBufferData.mLightPos, xmvLightPos);
	
	m_constantBufferData.mLightColor	= XMFLOAT4(1, 1, 1, 1);
	m_constantBufferData.mMeshColor		= XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	m_constantBufferData.mWorld			= XMMatrixTranspose(XMMatrixIdentity());

	memcpy(m_pCbvDataBegin, &m_constantBufferData, sizeof(m_constantBufferData));
	
	//
	// Constant Buffer Settings for Cube 1
	//

	if (GetAsyncKeyState('A') & 0x8000)
	{
		Translation1.x -= translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box1[i].position = Sum(vertices_Model_Box1_Temp[i].position, XMFLOAT3(Translation1.x, Translation1.y, Translation1.z));
		}
	}

	if (GetAsyncKeyState('D') & 0x8000)
	{
		Translation1.x += translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box1[i].position = Sum(vertices_Model_Box1_Temp[i].position, XMFLOAT3(Translation1.x, Translation1.y, Translation1.z));
		}
	}

	if (GetAsyncKeyState('W') & 0x8000)
	{
		Translation1.z += translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box1[i].position = Sum(vertices_Model_Box1_Temp[i].position, XMFLOAT3(Translation1.x, Translation1.y, Translation1.z));
		}
	}

	if (GetAsyncKeyState('S') & 0x8000)
	{
		Translation1.z -= translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box1[i].position = Sum(vertices_Model_Box1_Temp[i].position, XMFLOAT3(Translation1.x, Translation1.y, Translation1.z));
		}
	}

	if (GetAsyncKeyState('Z') & 0x8000)
	{
		Translation1.y -= translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box1[i].position = Sum(vertices_Model_Box1_Temp[i].position, XMFLOAT3(Translation1.x, Translation1.y, Translation1.z));
		}
	}

	if (GetAsyncKeyState('X') & 0x8000)
	{
		Translation1.y += translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box1[i].position = Sum(vertices_Model_Box1_Temp[i].position, XMFLOAT3(Translation1.x, Translation1.y, Translation1.z));
		}
	}	

	mTranslation_1 = XMMatrixTranslation(Translation1.x, Translation1.y, Translation1.z);
	m_constantBufferData.mWorld = XMMatrixTranspose(mTranslation_1);
	memcpy(m_pCbvDataBegin + 0 * 256, &m_constantBufferData, sizeof(m_constantBufferData));


	//
	// Constant Buffer Settings for Cube 2
	//

	if (GetAsyncKeyState('J') & 0x8000)
	{
		Translation2.x -= translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box2[i].position = Sum(vertices_Model_Box2_Temp[i].position, XMFLOAT3(Translation2.x, Translation2.y, Translation2.z));
		}
	}

	if (GetAsyncKeyState('L') & 0x8000)
	{
		Translation2.x += translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box2[i].position = Sum(vertices_Model_Box2_Temp[i].position, XMFLOAT3(Translation2.x, Translation2.y, Translation2.z));
		}
	}

	if (GetAsyncKeyState('I') & 0x8000)
	{
		Translation2.z += translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box2[i].position = Sum(vertices_Model_Box2_Temp[i].position, XMFLOAT3(Translation2.x, Translation2.y, Translation2.z));
		}
	}

	if (GetAsyncKeyState('K') & 0x8000)
	{
		Translation2.z -= translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box2[i].position = Sum(vertices_Model_Box2_Temp[i].position, XMFLOAT3(Translation2.x, Translation2.y, Translation2.z));
		}
	}

	if (GetAsyncKeyState('N') & 0x8000)
	{
		Translation2.y -= translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box2[i].position = Sum(vertices_Model_Box2_Temp[i].position, XMFLOAT3(Translation2.x, Translation2.y, Translation2.z));
		}
	}

	if (GetAsyncKeyState('M') & 0x8000)
	{
		Translation2.y += translation;

		for (int i = 0; i < 8; i++)
		{
			vertices_Model_Box2[i].position = Sum(vertices_Model_Box2_Temp[i].position, XMFLOAT3(Translation2.x, Translation2.y, Translation2.z));
		}
	}

	mTranslation_2 = XMMatrixTranslation(Translation2.x, Translation2.y, Translation2.z);
	m_constantBufferData.mWorld = XMMatrixTranspose(mTranslation_2);
	memcpy(m_pCbvDataBegin + 1 * 256, &m_constantBufferData, sizeof(m_constantBufferData));

	//
	// Constant Buffer Settings for Ground
	//
	m_constantBufferData.mWorld = XMMatrixTranspose(XMMatrixIdentity());
	m_constantBufferData.mMeshColor = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);
	memcpy(m_pCbvDataBegin + 2 * 256, &m_constantBufferData, sizeof(m_constantBufferData));

	//
	// Constant Buffer Settings for Intersections [Render Intersections with RED color]
	//
	m_constantBufferData.mWorld = XMMatrixTranspose(XMMatrixIdentity());
	m_constantBufferData.mMeshColor = XMFLOAT4(1.0f, 0.0f, 0.0f, 1.0f);
	memcpy(m_pCbvDataBegin + 3 * 256, &m_constantBufferData, sizeof(m_constantBufferData));

	//YENİ
	FIND_MIN_MAX_VERTICES_GENERATE_TRIANGLES();
	//BİTİS

	std::wostringstream outs;
	outs << "  Translation [BOX_1] : [ "
		<< Translation1.x << ", "
		<< Translation1.y << ", "
		<< Translation1.z << " ]        "

		<< "  Translation [BOX_2] : [ "
	    << Translation2.x << ", "
		<< Translation2.y << ", "
		<< Translation2.z << " ]";
	SetWindowText(m_hwnd, outs.str().c_str());

	//int msgboxID = MessageBox(NULL, (LPCWSTR)L"[ MESSAGE TEXT ]", (LPCWSTR)L"[ MESSAGE CAPTION ]", MB_DEFBUTTON1);
}


// Render the scene.
void OnRender()
{
	// Command list allocators can only be reset when the associated command lists have finished execution on the GPU; apps should use fences to determine GPU execution progress.
	ThrowIfFailed(m_commandAllocator->Reset());

	// However, when ExecuteCommandList() is called on a particular command list, that command list can then be reset at any time and must be before re-recording.
	ThrowIfFailed(m_commandList->Reset(m_commandAllocator.Get(), m_pipelineState_Phong.Get()));

	// Set necessary state.
	m_commandList->SetGraphicsRootSignature(m_rootSignature.Get());

	ID3D12DescriptorHeap* ppHeaps[] = { m_descriptorHeap.Get() };
	m_commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);

	m_commandList->RSSetViewports(1, &m_viewport);
	m_commandList->RSSetScissorRects(1, &m_scissorRect);

	// Indicate that the back buffer will be used as a render target.
	m_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(m_renderTargets[m_frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET));

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart(), m_frameIndex, m_rtvDescriptorSize);
	CD3DX12_CPU_DESCRIPTOR_HANDLE dsvHandle(m_dsvHeap->GetCPUDescriptorHandleForHeapStart());
	m_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);

	const float clearColor[] = { 0.0f, 0.2f, 0.4f, 1.0f };
	m_commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
	m_commandList->ClearDepthStencilView(m_dsvHeap->GetCPUDescriptorHandleForHeapStart(), D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, nullptr);

	//m_commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_POINTLIST);
	m_commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	m_commandList->SetGraphicsRootDescriptorTable(1, m_descriptorHeap->GetGPUDescriptorHandleForHeapStart());

	if (renderWireFrame)
		m_commandList->SetPipelineState(m_pipelineState_WireFrame.Get());
	else
		m_commandList->SetPipelineState(m_pipelineState_Phong.Get());

	// Render Ground 
	m_commandList->SetGraphicsRootConstantBufferView(0, m_constantBuffer->GetGPUVirtualAddress() + 2 * 256);
	m_commandList->IASetVertexBuffers(0, 1, &m_vertexBufferView_Ground);
	m_commandList->DrawInstanced(6, 1, 0, 0);


	// Render 1rst Cube
	m_commandList->SetGraphicsRootConstantBufferView(0, m_constantBuffer->GetGPUVirtualAddress() + 0 * 256);
	m_commandList->IASetVertexBuffers(0, 1, &m_vertexBufferView_Cube_1);
	m_commandList->IASetIndexBuffer(&m_indexBufferView_Cube_1);
	m_commandList->DrawIndexedInstanced(36, 1, 0, 0, 0);

	// Render 2nd Cube
	m_commandList->SetGraphicsRootConstantBufferView(0, m_constantBuffer->GetGPUVirtualAddress() + 1 * 256);
	m_commandList->IASetVertexBuffers(0, 1, &m_vertexBufferView_Cube_2);
	m_commandList->IASetIndexBuffer(&m_indexBufferView_Cube2);
	m_commandList->DrawIndexedInstanced(36, 1, 0, 0, 0);
	
	//YENİ
	// Render Intersections
	m_commandList->SetGraphicsRootConstantBufferView(0, m_constantBuffer->GetGPUVirtualAddress() + 3 * 256);
	m_commandList->IASetVertexBuffers(0, 1, &m_vertexBufferView_Intersections);
	m_commandList->DrawInstanced(36, 1, 0, 0);
	//BİTİŞ

	// Indicate that the back buffer will now be used to present.
	m_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(m_renderTargets[m_frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT));

	ThrowIfFailed(m_commandList->Close());

	// Execute the command list.
	ID3D12CommandList* ppCommandLists[] = { m_commandList.Get() };
	m_commandQueue->ExecuteCommandLists(_countof(ppCommandLists), ppCommandLists);

	// Present the frame.
	ThrowIfFailed(m_swapChain->Present(1, 0));

	WaitForPreviousFrame();
}


void WaitForPreviousFrame()
{
	// WAITING FOR THE FRAME TO COMPLETE BEFORE CONTINUING IS NOT BEST PRACTICE.
	// This is code implemented as such for simplicity. The D3D12HelloFrameBuffering
	// sample illustrates how to use fences for efficient resource usage and to maximize GPU utilization.

	// Signal and increment the fence value.
	const UINT64 fence = m_fenceValue;
	ThrowIfFailed(m_commandQueue->Signal(m_fence.Get(), fence));
	m_fenceValue++;

	// Wait until the previous frame is finished.
	if (m_fence->GetCompletedValue() < fence)
	{
		ThrowIfFailed(m_fence->SetEventOnCompletion(fence, m_fenceEvent));
		WaitForSingleObject(m_fenceEvent, INFINITE);
	}

	m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
}


void OnDestroy()
{
	// Ensure that the GPU is no longer referencing resources that are about to be cleaned up by the destructor.
	WaitForPreviousFrame();

	CloseHandle(m_fenceEvent);
}


_Use_decl_annotations_
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	InitWindow(hInstance, nCmdShow);

	OnInit();

	// Main message loop
	MSG msg = { 0 };
	while (WM_QUIT != msg.message)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else
		{
			OnUpdate();
			OnRender();
		}
	}

	OnDestroy();

	return (int)msg.wParam;
}


HRESULT InitWindow(HINSTANCE hInstance, int nCmdShow)
{
	// Register class
	WNDCLASSEX wcex;
	wcex.cbSize			= sizeof(WNDCLASSEX);
	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_TUTORIAL1);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName	= NULL;
	wcex.lpszClassName	= L"DX12 Box to Box";
	wcex.hIconSm = LoadIcon(wcex.hInstance, (LPCTSTR)IDI_TUTORIAL1);

	if (!RegisterClassEx(&wcex)) return E_FAIL;

	// Create window
	m_hinst = hInstance;
	RECT rc = { 0, 0, 1600, 900 };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	m_hwnd = CreateWindow(
				L"DX12 Box to Box", L"DX12 Box to Box Intersection Test",
				WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
				rc.right - rc.left, rc.bottom - rc.top, 
				NULL, NULL, hInstance, NULL);

	if (!m_hwnd) return E_FAIL;

	ShowWindow(m_hwnd, nCmdShow);

	return S_OK;
}


LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	HDC hdc;

	switch (message)
	{
		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
			EndPaint(hWnd, &ps);
			break;

		case WM_DESTROY:
			PostQuitMessage(0);
			break;

		case WM_LBUTTONDOWN:

		case WM_MBUTTONDOWN:

		case WM_RBUTTONDOWN:
			OnMouseDown(wParam, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
			return 0;

		case WM_LBUTTONUP:

		case WM_MBUTTONUP:

		case WM_RBUTTONUP:
			OnMouseUp(wParam, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
			return 0;

		case WM_MOUSEMOVE:
			OnMouseMove(wParam, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
			return 0;

		case WM_KEYDOWN:
			switch (wParam)
			{
				case 'P':
					if (pauseLight)  
						pauseLight = false;
					else
						pauseLight = true;
				return 0;

				case 'R':
					if (renderWireFrame)
						renderWireFrame = false;
					else
						renderWireFrame = true;
				return 0;

			}

		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
	}

	return 0;
}


_Use_decl_annotations_
void GetHardwareAdapter(IDXGIFactory2* pFactory, IDXGIAdapter1** ppAdapter)
{
	ComPtr<IDXGIAdapter1> adapter;
	*ppAdapter = nullptr;

	for (UINT adapterIndex = 0; DXGI_ERROR_NOT_FOUND != pFactory->EnumAdapters1(adapterIndex, &adapter); ++adapterIndex)
	{
		DXGI_ADAPTER_DESC1 desc;
		adapter->GetDesc1(&desc);

		if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
		{
			// Don't select the Basic Render Driver adapter.
			// If you want a software adapter, pass in "/warp" on the command line.
			continue;
		}

		// Check to see if the adapter supports Direct3D 12, but don't create the actual device yet.
		if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, _uuidof(ID3D12Device), nullptr)))
		{
			break;
		}
	}

	*ppAdapter = adapter.Detach();
}


void ThrowIfFailed(HRESULT hr)
{
	if (FAILED(hr))
	{
		throw std::exception();
	}
}


void OnMouseDown(WPARAM btnState, int x, int y)
{
	mLastMousePos.x = x;
	mLastMousePos.y = y;

	SetCapture(m_hwnd);
}


void OnMouseUp(WPARAM btnState, int x, int y)
{
	ReleaseCapture();
}


void OnMouseMove(WPARAM btnState, int x, int y)
{
	if ((btnState & MK_LBUTTON) != 0)
	{
		// Make each pixel correspond to a quarter of a degree.
		float dx = XMConvertToRadians(0.25f*static_cast<float>(mLastMousePos.x - x));
		float dy = XMConvertToRadians(0.25f*static_cast<float>(mLastMousePos.y - y));

		// Update angles based on input to orbit camera around box.
		mTheta += dx;
		mPhi += dy;

		// Restrict the angle mPhi.
		mPhi = Clamp(mPhi, 0.1f, Pi - 0.1f);
	}
	else if ((btnState & MK_RBUTTON) != 0)
	{
		// Make each pixel correspond to 0.005 unit in the scene.
		float dx = 0.05f*static_cast<float>(x - mLastMousePos.x);
		float dy = 0.05f*static_cast<float>(y - mLastMousePos.y);

		// Update the camera radius based on input.
		mRadius += dx - dy;

		// Restrict the radius.
		mRadius = Clamp(mRadius, 3.0f, 1000.0f);
	}

	mLastMousePos.x = x;
	mLastMousePos.y = y;
}


float Clamp(float x, float low, float high)
{
	return x < low ? low : (x > high ? high : x);
}


//
//   http://rastertek.com/dx11win10tut24.html
//   Tutorial 24: Loading Maya Models 
//
Vertex* Obj_Loader(char* filename, int* verticesCount, DWORD (& Indices) [36])
{
	ifstream fin;
	char input;

	// Initialize the counts.
	int vertexCount		= 0;
	int textureCount	= 0;
	int normalCount		= 0;
	int faceCount		= 0;

	// Open the file.
	fin.open(filename);

	// Read from the file and continue to read until the end of the file is reached.
	fin.get(input);
	while (!fin.eof())
	{
		// If the line starts with 'v' then count either the vertex, the texture coordinates, or the normal vector.
		if (input == 'v')
		{
			fin.get(input);
			if (input == ' ') { vertexCount++; }
			if (input == 't') { textureCount++; }
			if (input == 'n') { normalCount++; }
		}

		// If the line starts with 'f' then increment the face count.
		if (input == 'f')
		{
			fin.get(input);
			if (input == ' ') { faceCount++; }
		}

		// Otherwise read in the remainder of the line.
		while (input != '\n')
		{
			fin.get(input);
		}

		// Start reading the beginning of the next line.
		fin.get(input);
	}

	// Close the file.
	fin.close();

	VertexType* vertices, * texcoords, * normals;
	FaceType* faces;
	int vertexIndex, texcoordIndex, normalIndex, faceIndex, vIndex, tIndex, nIndex;
	char input2;

	// Initialize the four data structures.
	vertices	= new VertexType[vertexCount];
	texcoords	= new VertexType[textureCount];
	normals		= new VertexType[normalCount];
	faces		= new FaceType[faceCount];

	// Initialize the indexes.
	vertexIndex		= 0;
	texcoordIndex	= 0;
	normalIndex		= 0;
	faceIndex		= 0;

	// Open the file.
	fin.open(filename);

	// Read in the vertices, texture coordinates, and normals into the data structures.
	// Important: Also convert to left hand coordinate system since Maya uses right hand coordinate system.
	fin.get(input);
	while (!fin.eof())
	{
		if (input == 'v')
		{
			fin.get(input);

			// Read in the vertices.
			if (input == ' ')
			{
				fin >> vertices[vertexIndex].x >> vertices[vertexIndex].y >> vertices[vertexIndex].z;

				// Invert the Z vertex to change to left hand system.
				vertices[vertexIndex].z = vertices[vertexIndex].z * -1.0f;
				vertexIndex++;
			}

			// Read in the texture uv coordinates.
			if (input == 't')
			{
				fin >> texcoords[texcoordIndex].x >> texcoords[texcoordIndex].y;

				// Invert the V texture coordinates to left hand system.
				texcoords[texcoordIndex].y = 1.0f - texcoords[texcoordIndex].y;
				texcoordIndex++;
			}

			// Read in the normals.
			if (input == 'n')
			{
				fin >> normals[normalIndex].x >> normals[normalIndex].y >> normals[normalIndex].z;

				// Invert the Z normal to change to left hand system.
				normals[normalIndex].z = normals[normalIndex].z * -1.0f;
				normalIndex++;
			}
		}

		// Read in the faces.
		if (input == 'f')
		{
			fin.get(input);
			if (input == ' ')
			{
				// Read the face data in backwards to convert it to a left hand system from right hand system.
				fin >> faces[faceIndex].vIndex3 >> input2 >> faces[faceIndex].tIndex3 >> input2 >> faces[faceIndex].nIndex3
					>> faces[faceIndex].vIndex2 >> input2 >> faces[faceIndex].tIndex2 >> input2 >> faces[faceIndex].nIndex2
					>> faces[faceIndex].vIndex1 >> input2 >> faces[faceIndex].tIndex1 >> input2 >> faces[faceIndex].nIndex1;
				faceIndex++;
			}
		}

		// Read in the remainder of the line.
		while (input != '\n')
		{
			fin.get(input);
		}

		// Start reading the beginning of the next line.
		fin.get(input);
	}

	// Close the file.
	fin.close();

	//	MAYA'DA CUBE VERTEXLERININ INDISLERI BOYLE
	//               4_______________5
	//              /|              /|       
	//             / |             / |
	//            /  |            /  |
	//           /   |6          /   |
	//         2/______________3/    |7
	//         |    /          |    /
	//         |   /           |   /
	//         |  /            |  /
	//         | /             | /
	//         |/______________|/
	//         0               1

	*verticesCount = vertexIndex;
	Vertex* verticesModel = new Vertex[vertexIndex];

	// Now loop through all the faces and output the three vertices for each face.
	for (int i = 0; i < vertexIndex; i++)
	{
		verticesModel[i].position.x = vertices[i].x;
		verticesModel[i].position.y = vertices[i].y;
		verticesModel[i].position.z = vertices[i].z;

		verticesModel[i].texture.x = texcoords[i].x;
		verticesModel[i].texture.y = texcoords[i].y;

		verticesModel[i].normal.x = normals[i].x;
		verticesModel[i].normal.y = normals[i].y;
		verticesModel[i].normal.z = normals[i].z;
	}

	DWORD indice;
	int k = 0;
	for (int i = 0; i < faceIndex; i++)
	{
		Indices[k + 0] = faces[i].vIndex1 - 1;
		Indices[k + 1] = faces[i].vIndex2 - 1;
		Indices[k + 2] = faces[i].vIndex3 - 1;

		k += 3;
	}

	// CUBE ICIN NORMALLERI DAHA NORMAL GOZUKECEK SEKILDE GUNCELLEYELIM 
	{
		//verticesModel[0].normal = Normalize(Subtract(verticesModel[5].position, verticesModel[0].position));
		//verticesModel[1].normal = Normalize(Subtract(verticesModel[4].position, verticesModel[1].position));
		//verticesModel[2].normal = Normalize(Subtract(verticesModel[7].position, verticesModel[2].position));
		//verticesModel[3].normal = Normalize(Subtract(verticesModel[6].position, verticesModel[3].position));
		//verticesModel[4].normal = Normalize(Subtract(verticesModel[1].position, verticesModel[4].position));
		//verticesModel[5].normal = Normalize(Subtract(verticesModel[0].position, verticesModel[5].position));
		//verticesModel[6].normal = Normalize(Subtract(verticesModel[3].position, verticesModel[6].position));
		//verticesModel[7].normal = Normalize(Subtract(verticesModel[2].position, verticesModel[7].position));

		verticesModel[0].normal = XMFLOAT3(0, 1, 0);
		verticesModel[1].normal = XMFLOAT3(0, 1, 0);
		verticesModel[2].normal = XMFLOAT3(0, 1, 0);
		verticesModel[3].normal = XMFLOAT3(0, 1, 0);
		verticesModel[4].normal = XMFLOAT3(0, 1, 0);
		verticesModel[5].normal = XMFLOAT3(0, 1, 0);
		verticesModel[6].normal = XMFLOAT3(0, 1, 0);
		verticesModel[7].normal = XMFLOAT3(0, 1, 0);
	}

	// Release the four data structures.
	delete[] vertices;
	delete[] texcoords;
	delete[] normals;
	delete[] faces;

	return verticesModel;
}

XMFLOAT3 Cross(XMFLOAT3 V0, XMFLOAT3 V1)
{
	return
		XMFLOAT3
		(
			V0.y * V1.z - V0.z * V1.y,
			V0.z * V1.x - V0.x * V1.z,
			V0.x * V1.y - V0.y * V1.x
		);
}

float Dot(XMFLOAT3 V0, XMFLOAT3 V1)
{
	return V0.x * V1.x + V0.y * V1.y + V0.z * V1.z;
}

float Distance(XMFLOAT3 V0, XMFLOAT3 V1)
{
	return sqrt((V0.x - V1.x) * (V0.x - V1.x) + (V0.y - V1.y) * (V0.y - V1.y) + (V0.z - V1.z) * (V0.z - V1.z));
}

XMFLOAT3 fXMFLOAT3(float f, XMFLOAT3 V)
{
	return XMFLOAT3(f * V.x, f * V.y, f * V.z);
}

XMFLOAT3 Subtract(XMFLOAT3 V0, XMFLOAT3 V1)
{
	return
		XMFLOAT3
		(
			V1.x - V0.x,
			V1.y - V0.y,
			V1.z - V0.z
		);
}

XMFLOAT3 Sum(XMFLOAT3 V0, XMFLOAT3 V1)
{
	return
		XMFLOAT3
		(
			V1.x + V0.x,
			V1.y + V0.y,
			V1.z + V0.z
		);
}

XMFLOAT3 Div(float f, XMFLOAT3 V1)
{
	return
		XMFLOAT3
		(
			V1.x / f,
			V1.y / f,
			V1.z / f
		);
}

XMFLOAT3 Mul(float f, XMFLOAT3 V1)
{
	return
		XMFLOAT3
		(
			f * V1.x,
			f * V1.y,
			f * V1.z
		);
}

XMFLOAT3 Normalize(XMFLOAT3 V0)
{
	float L = sqrt(V0.x * V0.x + V0.y * V0.y + V0.z * V0.z);
	return
		XMFLOAT3
		(
			V0.x / L,
			V0.y / L,
			V0.z / L
		);
}

float Length(XMFLOAT3 V0)
{
	return sqrt(V0.x * V0.x + V0.y * V0.y + V0.z * V0.z);
}

//gonderdigimiz ısını ve yuzeyin kose noktalarını verip kesisim tespit yaparız
float Ray_Triangle_Intersection(XMFLOAT3 Ro, XMFLOAT3 Rd, XMFLOAT3 V0, XMFLOAT3 V1, XMFLOAT3 V2, XMFLOAT3 V3)
{
	float S, s1, s2, s3;

	XMFLOAT3 normal = Cross(Subtract(V0, V1), Subtract(V0, V2));
	float D = -Dot(normal, V0);

	if (abs(Dot(normal, Rd) - 0.0) < 0.000001) return -1.0f; // Işın Yüzeye paralel mi?

	//formulden yaptik, t > 0 ise kesisim olabilir.
	float t = -(Dot(normal, Ro) + D) / Dot(normal, Rd);

	//dikdortgeni, iki ucgene bolup ikisi icin alan testi yapariz.

	// For 1st triangle
	if (t > 0.0)
	{
		XMFLOAT3 R = Sum(Ro, Mul(t, Rd));

		S = Length(Cross(Subtract(V0, V1), Subtract(V0, V2)));
		s1 = Length(Cross(Subtract(V0, V1), Subtract(V0, R)));
		s2 = Length(Cross(Subtract(R, V1), Subtract(R, V2)));
		s3 = Length(Cross(Subtract(V0, R), Subtract(V0, V2)));

		float fark = abs(S - (s1 + s2 + s3));
		float epsilon = 0.05F;

		if (fark < epsilon) return t;
	}

	// For 2nd triangle
	if (t > 0.0)
	{
		XMFLOAT3 R = Sum(Ro, Mul(t, Rd));

		S = Length(Cross(Subtract(V0, V2), Subtract(V0, V3)));
		s1 = Length(Cross(Subtract(V0, V2), Subtract(V0, R)));
		s2 = Length(Cross(Subtract(R, V2), Subtract(R, V3)));
		s3 = Length(Cross(Subtract(V0, R), Subtract(V0, V3)));

		float fark = (float)abs(S - (s1 + s2 + s3));
		float epsilon = 0.05F;

		if (fark < epsilon) return t;
	}

	return -1.0;
}

//ışını alır ve verilen dikdortgen yuzeyi ile kesişim var mı diye kontrol eder
void Ray_Cube_Intersection(XMFLOAT3 Ro, XMFLOAT3 Rd, Vertex* Vertices_Box, float Line)
{
	//dikdortgen
	XMFLOAT3 V0 = Vertices_Box[0].position;
	XMFLOAT3 V1 = Vertices_Box[1].position;
	XMFLOAT3 V2 = Vertices_Box[2].position;
	XMFLOAT3 V3 = Vertices_Box[3].position;
	XMFLOAT3 V4 = Vertices_Box[4].position;
	XMFLOAT3 V5 = Vertices_Box[5].position;
	XMFLOAT3 V6 = Vertices_Box[6].position;
	XMFLOAT3 V7 = Vertices_Box[7].position;

	float t = -1.0;

	//verilen dikdörtgenin her bir yüzeyi için kesişim testini dener, her yüzey için bruteforce yapar gibi düşün, 
	//eger kesisim yakalarsa noktayi POINTS_INSIDE icerisine kaydeder.
	t = Ray_Triangle_Intersection(Ro, Rd, V3, V1, V0, V2);        // FRONT(0,1,2,3)
	if ((t > 0.0) && (t < Line)) { XMFLOAT3 R = Sum(Ro, Mul(t, Rd)); POINTS_INSIDE.push_back(R); } 

	t = Ray_Triangle_Intersection(Ro, Rd, V5, V7, V1, V3);        // RIGHT(1,3,5,7)
	if ((t > 0.0) && (t < Line)) { XMFLOAT3 R = Sum(Ro, Mul(t, Rd)); POINTS_INSIDE.push_back(R); }

	t = Ray_Triangle_Intersection(Ro, Rd, V2, V0, V6, V4);        // LEFT(0,2,4,6)
	if ((t > 0.0) && (t < Line)) { XMFLOAT3 R = Sum(Ro, Mul(t, Rd)); POINTS_INSIDE.push_back(R); }

	t = Ray_Triangle_Intersection(Ro, Rd, V4, V6, V7, V5);        // BACK(4,5,6,7)
	if ((t > 0.0) && (t < Line)) { XMFLOAT3 R = Sum(Ro, Mul(t, Rd)); POINTS_INSIDE.push_back(R); }

	t = Ray_Triangle_Intersection(Ro, Rd, V5, V3, V2, V4);        // UP(2,3,4,5)
	if ((t > 0.0) && (t < Line)) { XMFLOAT3 R = Sum(Ro, Mul(t, Rd)); POINTS_INSIDE.push_back(R); }

	t = Ray_Triangle_Intersection(Ro, Rd, V1, V7, V6, V0);        // DOWN(0,1,6,7)
	if ((t > 0.0) && (t < Line)) { XMFLOAT3 R = Sum(Ro, Mul(t, Rd)); POINTS_INSIDE.push_back(R); }
}

//koselerden ilgili yonlere isinlari yollariz, 1.box kosesinden 2.box yuzeyine isinlari yollar
void BOX_2_BOX_INTERSECTION_TEST(Vertex* Vertices_Box1, Vertex* Vertices_Box2)
{
	XMFLOAT3 V0 = Vertices_Box1[0].position;
	XMFLOAT3 V1 = Vertices_Box1[1].position;
	XMFLOAT3 V2 = Vertices_Box1[2].position;
	XMFLOAT3 V3 = Vertices_Box1[3].position;
	XMFLOAT3 V4 = Vertices_Box1[4].position;
	XMFLOAT3 V5 = Vertices_Box1[5].position;
	XMFLOAT3 V6 = Vertices_Box1[6].position;
	XMFLOAT3 V7 = Vertices_Box1[7].position;

	POINTS_INSIDE.clear();

	XMFLOAT3 Ro; XMFLOAT3 Rd; float Line;

	// Işın yollarken 8 köşe noktasından 4'ünü seçip o 4'ünden 3'er ışın yollamak yeterli
	// Yalnız o 4 köşe noktasını akıllı seçmeliyiz. Buna dair Drive'da bir Visio çizimimiz var

	Ro = V2; // [V2->V0] [V2->V3] [V2->V4], 3 FARKLI YONE ISINI YOLLARIZ
	Rd = Subtract(V2, V0); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V2, V3); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V2, V4); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);

	Ro = V1;
	Rd = Subtract(V1, V0); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V1, V3); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V1, V7); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);

	Ro = V5;
	Rd = Subtract(V5, V7); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V5, V3); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V5, V4); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);

	Ro = V6;
	Rd = Subtract(V6, V7); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V6, V0); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);
	Rd = Subtract(V6, V2); Line = Length(Rd); Ray_Cube_Intersection(Ro, Normalize(Rd), Vertices_Box2, Line);

}


//ELDE EDİLEN BULUNABİLEN VERTEX LİSTESİNDEN HER BİR KÖŞEYİ ELDE ETME FONKSİYONLARI
void FIND_MIN_MAX_VERTICES_GENERATE_TRIANGLES()
{
	vector<XMFLOAT3> vertexLIST;
	const float epsilon = 0.001f;

	//once birinci'den ikincinin yuzeyine ısın yollar
	BOX_2_BOX_INTERSECTION_TEST(vertices_Model_Box1, vertices_Model_Box2);
	for (int i = 0; i < (int)POINTS_INSIDE.size(); i++)
	{
		bool samePointFound = false;

		for (int j = 0; j < (int)vertexLIST.size(); j++)
		{
			if (Distance(vertexLIST[j], POINTS_INSIDE[i]) < epsilon) samePointFound = true;
		}

		if (!samePointFound) vertexLIST.push_back(POINTS_INSIDE[i]);
	}

	//sonra ikinci'den birincinin yuzeyine ısın yollar
	BOX_2_BOX_INTERSECTION_TEST(vertices_Model_Box2, vertices_Model_Box1);
	for (int i = 0; i < (int)POINTS_INSIDE.size(); i++)
	{
		bool samePointFound = false;

		for (int j = 0; j < (int)vertexLIST.size(); j++)
		{
			if (Distance(vertexLIST[j], POINTS_INSIDE[i]) < epsilon) samePointFound = true;
		}

		if (!samePointFound) vertexLIST.push_back(POINTS_INSIDE[i]);
	}

	float Box1_MinX = vertices_Model_Box1[0].position.x;
	float Box1_MaxX = vertices_Model_Box1[0].position.x;
	float Box1_MinY = vertices_Model_Box1[0].position.y;
	float Box1_MaxY = vertices_Model_Box1[0].position.y;
	float Box1_MinZ = vertices_Model_Box1[0].position.z;
	float Box1_MaxZ = vertices_Model_Box1[0].position.z;

	float Box2_MinX = vertices_Model_Box2[0].position.x;
	float Box2_MaxX = vertices_Model_Box2[0].position.x;
	float Box2_MinY = vertices_Model_Box2[0].position.y;
	float Box2_MaxY = vertices_Model_Box2[0].position.y;
	float Box2_MinZ = vertices_Model_Box2[0].position.z;
	float Box2_MaxZ = vertices_Model_Box2[0].position.z;

	for (int i = 0; i < 8; i++)
	{
		if (vertices_Model_Box1[i].position.x < Box1_MinX) Box1_MinX = vertices_Model_Box1[i].position.x;
		if (vertices_Model_Box1[i].position.x > Box1_MaxX) Box1_MaxX = vertices_Model_Box1[i].position.x;
		if (vertices_Model_Box1[i].position.y < Box1_MinY) Box1_MinY = vertices_Model_Box1[i].position.y;
		if (vertices_Model_Box1[i].position.y > Box1_MaxY) Box1_MaxY = vertices_Model_Box1[i].position.y;
		if (vertices_Model_Box1[i].position.z < Box1_MinZ) Box1_MinZ = vertices_Model_Box1[i].position.z;
		if (vertices_Model_Box1[i].position.z > Box1_MaxZ) Box1_MaxZ = vertices_Model_Box1[i].position.z;

		if (vertices_Model_Box2[i].position.x < Box2_MinX) Box2_MinX = vertices_Model_Box2[i].position.x;
		if (vertices_Model_Box2[i].position.x > Box2_MaxX) Box2_MaxX = vertices_Model_Box2[i].position.x;
		if (vertices_Model_Box2[i].position.y < Box2_MinY) Box2_MinY = vertices_Model_Box2[i].position.y;
		if (vertices_Model_Box2[i].position.y > Box2_MaxY) Box2_MaxY = vertices_Model_Box2[i].position.y;
		if (vertices_Model_Box2[i].position.z < Box2_MinZ) Box2_MinZ = vertices_Model_Box2[i].position.z;
		if (vertices_Model_Box2[i].position.z > Box2_MaxZ) Box2_MaxZ = vertices_Model_Box2[i].position.z;
	}

	for (int i = 0; i < 8; i++)
	{
		XMFLOAT3 Box1_Vertex = vertices_Model_Box1[i].position;
		bool Box1_Vertex_Inside_Box2 =
			Box1_Vertex.x >= Box2_MinX - epsilon && Box1_Vertex.x <= Box2_MaxX + epsilon &&
			Box1_Vertex.y >= Box2_MinY - epsilon && Box1_Vertex.y <= Box2_MaxY + epsilon &&
			Box1_Vertex.z >= Box2_MinZ - epsilon && Box1_Vertex.z <= Box2_MaxZ + epsilon;

		if (Box1_Vertex_Inside_Box2)
		{
			bool samePointFound = false;

			for (int j = 0; j < (int)vertexLIST.size(); j++)
			{
				if (Distance(vertexLIST[j], Box1_Vertex) < epsilon) samePointFound = true;
			}

			if (!samePointFound) vertexLIST.push_back(Box1_Vertex);
		}

		XMFLOAT3 Box2_Vertex = vertices_Model_Box2[i].position;
		bool Box2_Vertex_Inside_Box1 =
			Box2_Vertex.x >= Box1_MinX - epsilon && Box2_Vertex.x <= Box1_MaxX + epsilon &&
			Box2_Vertex.y >= Box1_MinY - epsilon && Box2_Vertex.y <= Box1_MaxY + epsilon &&
			Box2_Vertex.z >= Box1_MinZ - epsilon && Box2_Vertex.z <= Box1_MaxZ + epsilon;

		if (Box2_Vertex_Inside_Box1)
		{
			bool samePointFound = false;

			for (int j = 0; j < (int)vertexLIST.size(); j++)
			{
				if (Distance(vertexLIST[j], Box2_Vertex) < epsilon) samePointFound = true;
			}

			if (!samePointFound) vertexLIST.push_back(Box2_Vertex);
		}
	}

	if (vertexLIST.size() == 0)
	{
		Vertex emptyVertex;
		emptyVertex.position = XMFLOAT3(0, 0, 0);
		emptyVertex.normal = XMFLOAT3(0, 1, 0);
		emptyVertex.texture = XMFLOAT2(0, 0);

		intersected_Faces.clear();

		for (int i = 0; i < 36; i++)
		{
			intersected_Faces.push_back(emptyVertex);
		}

		if (m_MappedData_for_m_vertexBufferView_Intersections != nullptr)
		{
			memcpy(m_MappedData_for_m_vertexBufferView_Intersections, &intersected_Faces[0], 36 * sizeof(Vertex));
		}

		return;
	}

	XMFLOAT3 V[8];
	V[0] = FIND_V0(vertexLIST);
	V[1] = FIND_V1(vertexLIST);
	V[2] = FIND_V2(vertexLIST);
	V[3] = FIND_V3(vertexLIST);
	V[4] = FIND_V4(vertexLIST);
	V[5] = FIND_V5(vertexLIST);
	V[6] = FIND_V6(vertexLIST);
	V[7] = FIND_V7(vertexLIST);

	//8 koseden 12 tane ucgen uretmek icin
	int Indices[36] =
	{
		0, 1, 2, 2, 1, 3, // FRONT
		2, 3, 4, 4, 3, 5, // UP
		4, 5, 6, 6, 5, 7, // BACK
		6, 7, 0, 0, 7, 1, // DOWN
		1, 7, 3, 3, 7, 5, // RIGHT
		6, 0, 4, 4, 0, 2  // LEFT
	};

	intersected_Faces.clear();
	for (int i = 0; i < 36; i++)
	{
		Vertex intersectionVertex;
		intersectionVertex.position = V[Indices[i]];
		intersectionVertex.normal = XMFLOAT3(0, 1, 0);
		intersectionVertex.texture = XMFLOAT2(0, 0);

		intersected_Faces.push_back(intersectionVertex);
	}

	if (m_MappedData_for_m_vertexBufferView_Intersections != nullptr)
	{
		memcpy(m_MappedData_for_m_vertexBufferView_Intersections, &intersected_Faces[0], 36 * sizeof(Vertex));
	}

}

XMFLOAT3 FIND_V0(vector<XMFLOAT3> vertexLIST)
{
	float minX = vertexLIST[0].x;
	float minY = vertexLIST[0].y;
	float minZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x < minX) minX = vertexLIST[i].x;
		if (vertexLIST[i].y < minY) minY = vertexLIST[i].y;
		if (vertexLIST[i].z < minZ) minZ = vertexLIST[i].z;
	}

	return XMFLOAT3(minX, minY, minZ);
}

XMFLOAT3 FIND_V1(vector<XMFLOAT3> vertexLIST)
{
	float maxX = vertexLIST[0].x;
	float minY = vertexLIST[0].y;
	float minZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x > maxX) maxX = vertexLIST[i].x;
		if (vertexLIST[i].y < minY) minY = vertexLIST[i].y;
		if (vertexLIST[i].z < minZ) minZ = vertexLIST[i].z;
	}

	return XMFLOAT3(maxX, minY, minZ);
}

XMFLOAT3 FIND_V2(vector<XMFLOAT3> vertexLIST)
{
	float minX = vertexLIST[0].x;
	float maxY = vertexLIST[0].y;
	float minZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x < minX) minX = vertexLIST[i].x;
		if (vertexLIST[i].y > maxY) maxY = vertexLIST[i].y;
		if (vertexLIST[i].z < minZ) minZ = vertexLIST[i].z;
	}

	return XMFLOAT3(minX, maxY, minZ);
}

XMFLOAT3 FIND_V3(vector<XMFLOAT3> vertexLIST)
{
	float maxX = vertexLIST[0].x;
	float maxY = vertexLIST[0].y;
	float minZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x > maxX) maxX = vertexLIST[i].x;
		if (vertexLIST[i].y > maxY) maxY = vertexLIST[i].y;
		if (vertexLIST[i].z < minZ) minZ = vertexLIST[i].z;
	}

	return XMFLOAT3(maxX, maxY, minZ);
}

XMFLOAT3 FIND_V4(vector<XMFLOAT3> vertexLIST)
{
	float minX = vertexLIST[0].x;
	float maxY = vertexLIST[0].y;
	float maxZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x < minX) minX = vertexLIST[i].x;
		if (vertexLIST[i].y > maxY) maxY = vertexLIST[i].y;
		if (vertexLIST[i].z > maxZ) maxZ = vertexLIST[i].z;
	}

	return XMFLOAT3(minX, maxY, maxZ);
}

XMFLOAT3 FIND_V5(vector<XMFLOAT3> vertexLIST)
{
	float maxX = vertexLIST[0].x;
	float maxY = vertexLIST[0].y;
	float maxZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x > maxX) maxX = vertexLIST[i].x;
		if (vertexLIST[i].y > maxY) maxY = vertexLIST[i].y;
		if (vertexLIST[i].z > maxZ) maxZ = vertexLIST[i].z;
	}

	return XMFLOAT3(maxX, maxY, maxZ);
}

XMFLOAT3 FIND_V6(vector<XMFLOAT3> vertexLIST)
{
	float minX = vertexLIST[0].x;
	float minY = vertexLIST[0].y;
	float maxZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x < minX) minX = vertexLIST[i].x;
		if (vertexLIST[i].y < minY) minY = vertexLIST[i].y;
		if (vertexLIST[i].z > maxZ) maxZ = vertexLIST[i].z;
	}

	return XMFLOAT3(minX, minY, maxZ);
}

XMFLOAT3 FIND_V7(vector<XMFLOAT3> vertexLIST)
{
	float maxX = vertexLIST[0].x;
	float minY = vertexLIST[0].y;
	float maxZ = vertexLIST[0].z;

	for (int i = 1; i < (int)vertexLIST.size(); i++)
	{
		if (vertexLIST[i].x > maxX) maxX = vertexLIST[i].x;
		if (vertexLIST[i].y < minY) minY = vertexLIST[i].y;
		if (vertexLIST[i].z > maxZ) maxZ = vertexLIST[i].z;
	}

	return XMFLOAT3(maxX, minY, maxZ);
}
