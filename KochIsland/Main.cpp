#include "wtaPolygon.hpp"

constexpr auto PADDING(20l);
constexpr auto DEPTH(4u);

auto gScale(.6);

void GenerateMinkowskiCurve(wta::Polygon_t& result, const wta::Point_t& pa, const wta::Point_t& pb, UINT depth)
{
	if(depth)
	{
		const auto pc(pb - pa);
		const auto pd(pc.square());
		const auto len(std::sqrt(pd.sum()) / 4.);
		const auto angle(pc.atan2());
		const wta::Point_t fna(std::cos(angle), std::sin(angle));
		const wta::Polygon_t pattern
		{
			{0., 0.},
			{1., 0.},
			{1., 1.},
			{2., 1.},
			{2., 0.},
			{3., 0.},
			{3., -1.},
			{4., -1.},
			{4., 0.}
		};

		for(std::size_t i{}; i + 1 < pattern.size(); ++i)
		{
			const auto& p1(pattern[i]);
			const auto& p2(pattern[i + 1]);

			wta::Point_t start(p1.getx() * fna.getx() - p1.gety() * fna.gety(), p1.getx() * fna.gety() + p1.gety() * fna.getx());
			start *= len;
			start += pa;

			wta::Point_t end(p2.getx() * fna.getx() - p2.gety() * fna.gety(), p2.getx() * fna.gety() + p2.gety() * fna.getx());
			end *= len;
			end += pa;

			GenerateMinkowskiCurve(result, start, end, depth - 1);
		}
	}
	else
	{
		result.push_back(pa);
	}
}

wta::Polygon_t GenerateKochIsland(const RECT& rc)
{
	const wta::iPoint_t LeftTop(rc.left, rc.top);
	const wta::iPoint_t RightBottom(rc.right, rc.bottom);
	auto dimensions(RightBottom - LeftTop);
	dimensions -= 2 * PADDING;

	const auto size(gScale * dimensions.min());
	auto offset(LeftTop + RightBottom);
	wta::Point_t foffset(offset);
	foffset -= size;
	foffset /= 2.;

	const auto topLeft(foffset);
	auto topRight(foffset);
	topRight.addx(size);
	const auto bottomRight(foffset + size);
	auto bottomLeft(foffset);
	bottomLeft.addy(size);
	wta::Polygon_t result;

	GenerateMinkowskiCurve(result, topLeft, topRight, DEPTH);
	GenerateMinkowskiCurve(result, topRight, bottomRight, DEPTH);
	GenerateMinkowskiCurve(result, bottomRight, bottomLeft, DEPTH);
	GenerateMinkowskiCurve(result, bottomLeft, topLeft, DEPTH);

	result.push_back(topLeft);
	return result;
}

void DrawFractal(HDC hdc, const RECT& rc)
{
	const auto Polygon(GenerateKochIsland(rc));
	auto pen(CreatePen(PS_SOLID, 1, wta::WHITE));
	auto oldPen(SelectObject(hdc, pen));

	for(std::size_t i{}; i + 1 < Polygon.size(); ++i)
	{
		const auto& p1(Polygon[i].getPOINT());
		const auto& p2(Polygon[i + 1].getPOINT());

		MoveToEx(hdc, p1.x, p1.y, nullptr);
		LineTo(hdc, p2.x, p2.y);
	}

	SelectObject(hdc, oldPen);
	DeleteObject(pen);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	LRESULT ret{};

	switch(msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if(wParam == VK_ESCAPE)
		{
			PostMessageW(hwnd, WM_CLOSE, wParam, lParam);
		}
		break;

	case WM_MOUSEWHEEL:
	{
		const auto delta(GET_WHEEL_DELTA_WPARAM(wParam));
		constexpr auto lscale(1.1);

		if(delta > 0)
		{
			gScale *= lscale;
		}
		else if(delta < 0)
		{
			gScale /= lscale;
		}

		gScale = std::clamp(gScale, 0.01, 10.0);
		InvalidateRect(hwnd, nullptr, TRUE);
		break;
	}

	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		auto hdc(BeginPaint(hwnd, &ps));

		RECT rc{};
		GetClientRect(hwnd, &rc);

		SetBkMode(hdc, TRANSPARENT);
		SetDCBrushColor(hdc, wta::BLACK);

		auto brush(static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
		FillRect(hdc, &rc, brush);

		DrawFractal(hdc, rc);

		EndPaint(hwnd, &ps);
		break;
	}

	case WM_SIZE:
		InvalidateRect(hwnd, nullptr, TRUE);
		break;

	default:
		ret = DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	return ret;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	const WNDCLASSEXW wc
	{
		.cbSize{sizeof(WNDCLASSEXW)},
		.style{CS_HREDRAW | CS_VREDRAW},
		.lpfnWndProc{WindowProc},
		.cbClsExtra{},
		.cbWndExtra{},
		.hInstance{hInstance},
		.hIcon{LoadIconW(nullptr, IDI_APPLICATION)},
		.hCursor{LoadCursorW(nullptr, IDC_ARROW)},
		.hbrBackground{static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))},
		.lpszMenuName{nullptr},
		.lpszClassName{L"KochIslandClass"},
		.hIconSm{}
	};

	if(!RegisterClassExW(&wc))
	{
		return EXIT_FAILURE;
	}

	const wta::iPoint_t dimensions(800);
	auto hwnd(CreateWindowExW(0, wc.lpszClassName, L"Koch Island", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		dimensions.getx(), dimensions.gety(), nullptr, nullptr, hInstance, nullptr));

	if(!hwnd)
	{
		return EXIT_FAILURE;
	}

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg{};

	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return static_cast<int>(msg.wParam);
}
