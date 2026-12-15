// C_GraphWrapper

//class to init and use SDL3 on different OS
// supports windows, mac and linux.

#include "graph.h"
#include <math.h>

C_GraphWrapper* C_GraphWrapper::s_pTheGraph = NULL;

SDL_Renderer* C_GraphWrapper::m_pRenderer = NULL;

C_GraphWrapper::C_GraphWrapper() : m_pWindow(NULL)
{
	m_bFullScreen = false;

	s_pTheGraph = this;

	SetBltColor(NULL);
}

C_GraphWrapper::~C_GraphWrapper()
{
	s_pTheGraph = NULL;

	int i, iSize = (int)m_clTextureList.size();
	for (i = 0; i < iSize; i++) {
		S_TextureData* pstTexture = &m_clTextureList[i];
		FreeTextureAbs(pstTexture->hTexture);
	}

	KillWindow();
}

void C_GraphWrapper::SetWindowTitle(const char* szWndTitle)
{
	//set the title
	if (m_pWindow) SDL_SetWindowTitle(m_pWindow, szWndTitle);
}

//properly kill the window
bool C_GraphWrapper::KillWindow()
{
	bool bResult = true;

	if (m_pWindow)
	{
		SDL_DestroyWindow(m_pWindow);
		SDL_Quit();
	}

	m_bFullScreen = false;

	return bResult;
}

RESIZECALLBACKTYPE C_GraphWrapper::s_pResizeCallback = NULL;
bool C_GraphWrapper::resizingEventWatcher(void* data, SDL_Event* event)
{
	if (s_pResizeCallback == NULL) return false;

	if (event->type == SDL_EVENT_WINDOW_RESIZED) {
		SDL_Window* win = SDL_GetWindowFromID(event->window.windowID);
		if (win == (SDL_Window*)data) {
			int w, h;
			SDL_GetWindowSize(win, &w, &h);
			GetGraphWrapperObject()->SetSize(w, h);
			s_pResizeCallback();
		}
	}
	return false;
}
void C_GraphWrapper::SetLiveResizeCallback(RESIZECALLBACKTYPE call)
{
	s_pResizeCallback = call;
}

bool C_GraphWrapper::SetSize(int iWidth, int iHeight)
{
	if (m_bFullScreen) return false;

	m_iWidth = iWidth;
	m_iHeight = iHeight;

	return true;
}

bool C_GraphWrapper::SetMode(int iWidth, int iHeight, bool bFullScreen, bool bResize)
{
	//make sure no mode is set
	KillWindow();

	m_bFullScreen = bFullScreen;
	m_iWidth = iWidth;
	m_iHeight = iHeight;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		return false;
	}

	if (!(m_pWindow = SDL_CreateWindow("SDL UNTITLED",
		m_iWidth, m_iHeight, (bResize ? SDL_WINDOW_RESIZABLE : 0) | SDL_WINDOW_INPUT_FOCUS)))
	{
		return false;
	}

	SDL_AddEventWatch(resizingEventWatcher, m_pWindow);

	m_pRenderer = SDL_CreateRenderer(m_pWindow, NULL);
	//checking for SDL initialization error
	//const char* sdl_error = SDL_GetError();
	//if (*sdl_error != '\0') {
	//	return false;
	//} //on linux we get "That operation is not supported" - but it still works
	SDL_SetRenderVSync(m_pRenderer, 1);

	C_Image::SetDefaultFormat(_RGBA8888); //make the image class operate with RGBA as in SDL

	return true;
}

void C_GraphWrapper::Flip()
{
	//update screen
	SDL_RenderPresent(m_pRenderer);
	SDL_RenderClear(m_pRenderer);
}

//texture and draw functions
SDL_Texture* C_GraphWrapper::GetTexture(char* szFilename, char* szResname)
{
	SDL_Texture* hTexture = NULL;
	S_TextureData stTextureData;

	int i, iSize = (int)m_clTextureList.size();
	for (i = 0; i < iSize; i++) {
		S_TextureData* pstTexture = &m_clTextureList[i];
		if (strncmp(pstTexture->szFilename, szFilename, TX_MAXNAMESIZE - 1) == 0) {
			hTexture = pstTexture->hTexture;
			pstTexture->iRefCount++;
		}
	}

	if (hTexture == NULL) { //texture not loaded; load
		stTextureData.iRefCount = 1;
		strncpy(stTextureData.szFilename, szFilename, TX_MAXNAMESIZE);

		if (szResname)
			strncpy(stTextureData.szResname, szResname, TX_MAXNAMESIZE);
		else
			stTextureData.szResname[0] = 0;

		stTextureData.szFilename[TX_MAXNAMESIZE - 1] = 0; //be sure to NULLterminate
		stTextureData.szResname[TX_MAXNAMESIZE - 1] = 0; //be sure to NULLterminate

		if ((hTexture = LoadTexture(szFilename, szResname)) != NULL)
		{
			stTextureData.hTexture = hTexture;
			m_clTextureList.push_back(stTextureData);
		}
	}

	return hTexture;
}

void C_GraphWrapper::ReloadTextures()
{
	int i, iSize = (int)m_clTextureList.size();
	for (i = 0; i < iSize; i++) {
		S_TextureData* pstTexture = &m_clTextureList[i];
		if (pstTexture->hTexture)
			SDL_DestroyTexture(pstTexture->hTexture);
		pstTexture->hTexture = LoadTexture(pstTexture->szFilename, pstTexture->szResname);
	}
}

SDL_Texture* C_GraphWrapper::LoadTexture(C_Image* pSrcImg)
{
	SDL_Texture* texture = NULL;
	SDL_Surface* surf8;

	int iWidth, iHeight, iPixelFmt;
	uint8_t* pBuf;

	if (pSrcImg) {
		pSrcImg->ExpandToCompatibleDim();
		pSrcImg->GetInfo(NULL, NULL, &iPixelFmt);
		iWidth = pSrcImg->m_iTextureW;
		iHeight = pSrcImg->m_iTextureH;
		pSrcImg->GetBufferMemory(&pBuf, NULL);

		int iPixelSize = iPixelFmt & 0x0f;

		surf8 = NULL;
		switch (iPixelSize) {
		case 1: break; //no support
		case 2: break; //not yet
		case 3:
			surf8 = SDL_CreateSurfaceFrom(iWidth, iHeight, SDL_PIXELFORMAT_RGB24, (void*)pBuf, iWidth * 3);
			break;
		case 4:
			surf8 = SDL_CreateSurfaceFrom(iWidth, iHeight, SDL_PIXELFORMAT_RGBA32, (void*)pBuf, iWidth * 4);
			break;
		}

		if (surf8)
		{
			texture = SDL_CreateTextureFromSurface(m_pRenderer, surf8);
			SDL_DestroySurface(surf8);
		}
		else
		{
			//const char *sdl_error = SDL_GetError();
			//if(*sdl_error != '\0')
			//	printf("%d %d SDL Error: %s", iWidth, iHeight, sdl_error);
		}
	}

	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
	return texture;
}

SDL_Texture* C_GraphWrapper::LoadTexture(char* szFilename, char* szResname)
{
	bool bResult;
	C_Image* pImg;
	SDL_Texture* texture = NULL;
	char* szResname2 = szResname;

	if (szResname && szResname[0] == 0)
		szResname2 = NULL;

	pImg = new C_Image(szFilename, szResname2, &bResult, _RGBA8888);

	if (bResult)
		texture = LoadTexture(pImg);

	delete pImg;

	return texture;
}

SDL_Texture* C_GraphWrapper::LoadTextureAbs(C_Image* pSrcImg)
{
	return LoadTexture(pSrcImg);
}

void C_GraphWrapper::FreeTextureAbs(SDL_Texture* hTexture)
{
	SDL_DestroyTexture(hTexture);
}

bool C_GraphWrapper::Blt(SDL_Texture* hTexture, int iW, int iH, int iX, int iY, bool bTransparent)
{
	if (!hTexture)
		return false;

	int iWidth = hTexture->w, iHeight = hTexture->h;
	if (iWidth <= 0 || iHeight <= 0)
		return false; //texture size not supported

	//float maxh = (float)iH / iHeight;
	//float maxw = (float)iW / iWidth;

	if (bTransparent) SDL_SetTextureBlendMode(hTexture, SDL_BLENDMODE_BLEND);
	else SDL_SetTextureBlendMode(hTexture, SDL_BLENDMODE_NONE);

	SDL_SetTextureAlphaMod(hTexture, Uint8(m_stBltColor.a * 255));
	SDL_SetTextureColorMod(hTexture, Uint8(m_stBltColor.r * 255), Uint8(m_stBltColor.g * 255), Uint8(m_stBltColor.b * 255));

	SDL_FRect dst_r, src_r;
	src_r.x = 0;
	src_r.y = 0;
	src_r.w = (float)iW;
	src_r.h = (float)iH;
	dst_r.x = (float)iX;
	dst_r.y = (float)iY;
	dst_r.w = (float)iW;
	dst_r.h = (float)iH;

	SDL_SetRenderViewport(m_pRenderer, NULL);
	//render texture to screen
	SDL_RenderTexture(m_pRenderer, hTexture, &src_r, &dst_r);

	return true;
}

bool C_GraphWrapper::Blt(SDL_Texture* hTexture, int iW, int iH, S_Rect* pSrcRect, int iX, int iY, bool bTransparent)
{
	if (!hTexture)
		return false;

	if (pSrcRect == NULL)
		return Blt(hTexture, iW, iH, iX, iY, bTransparent);

	int iWidth = hTexture->w, iHeight = hTexture->h;
	if (iWidth <= 0 || iHeight <= 0)
		return false; //texture size not supported

	if (bTransparent) SDL_SetTextureBlendMode(hTexture, SDL_BLENDMODE_BLEND);
	else SDL_SetTextureBlendMode(hTexture, SDL_BLENDMODE_NONE);

	SDL_SetTextureAlphaMod(hTexture, Uint8(m_stBltColor.a * 255));
	SDL_SetTextureColorMod(hTexture, Uint8(m_stBltColor.r * 255), Uint8(m_stBltColor.g * 255), Uint8(m_stBltColor.b * 255));

	SDL_FRect dst_r, src_r;
	src_r.x = (float)pSrcRect->x;
	src_r.y = (float)pSrcRect->y;
	src_r.w = (float)pSrcRect->width;
	src_r.h = (float)pSrcRect->height;
	dst_r.x = (float)iX;
	dst_r.y = (float)iY;
	dst_r.w = (float)pSrcRect->width;
	dst_r.h = (float)pSrcRect->height;

	SDL_SetRenderViewport(m_pRenderer, NULL);
	//render texture to screen
	SDL_RenderTexture(m_pRenderer, hTexture, &src_r, &dst_r);

	return true;
}

bool C_GraphWrapper::Blt(SDL_Texture* hTexture, int iW, int iH, S_Rect* pSrcRect, S_Rect* pDstRect, bool bTransparent)
{
	if (!hTexture)
		return false;
	if (pDstRect == NULL)
		return false;

	int iWidth = hTexture->w, iHeight = hTexture->h;
	if (iWidth <= 0 || iHeight <= 0)
		return false; //texture size not supported

	if (bTransparent) SDL_SetTextureBlendMode(hTexture, SDL_BLENDMODE_BLEND);
	else SDL_SetTextureBlendMode(hTexture, SDL_BLENDMODE_NONE);

	SDL_SetTextureAlphaMod(hTexture, Uint8(m_stBltColor.a * 255));
	SDL_SetTextureColorMod(hTexture, Uint8(m_stBltColor.r * 255), Uint8(m_stBltColor.g * 255), Uint8(m_stBltColor.b * 255));

	SDL_FRect dst_r, src_r;
	if (pSrcRect) {
		src_r.x = (float)pSrcRect->x;
		src_r.y = (float)pSrcRect->y;
		src_r.w = (float)pSrcRect->width;
		src_r.h = (float)pSrcRect->height;
	}
	else {
		src_r.x = 0;
		src_r.y = 0;
		src_r.w = (float)iW;
		src_r.h = (float)iH;
	}
	dst_r.x = (float)pDstRect->x;
	dst_r.y = (float)pDstRect->y;
	dst_r.w = (float)pDstRect->width;
	dst_r.h = (float)pDstRect->height;

	SDL_SetRenderViewport(m_pRenderer, NULL);
	//render texture to screen
	SDL_RenderTexture(m_pRenderer, hTexture, &src_r, &dst_r);

	return true;
}

bool C_GraphWrapper::Blt(C_Image* pSrcImg, S_Rect* pSrcRect, int iX, int iY, bool bTransparent)
{
	bool bResult = false;

	if (!pSrcImg) return false;
	if (pSrcImg->m_hTexture == 0) pSrcImg->m_hTexture = LoadTextureAbs(pSrcImg);

	if (pSrcImg->m_hTexture) {
		bResult = Blt(pSrcImg->m_hTexture, pSrcImg->m_iWidth, pSrcImg->m_iHeight,
			pSrcRect, iX, iY, bTransparent);
	}
	return bResult;
}

bool C_GraphWrapper::Blt(C_Image* pSrcImg, S_Rect* pSrcRect, S_Rect* pDstRect, bool bTransparent)
{
	bool bResult = false;

	if (pSrcImg->m_hTexture == 0) pSrcImg->m_hTexture = LoadTextureAbs(pSrcImg);

	if (pSrcImg->m_hTexture) {
		bResult = Blt(pSrcImg->m_hTexture, pSrcImg->m_iWidth, pSrcImg->m_iHeight,
			pSrcRect, pDstRect, bTransparent);
	}
	return bResult;
}

void C_GraphWrapper::SetBltColor(S_FColor* pColor)
{
	if (pColor == NULL) m_stBltColor = S_FCOLORMAKE(1, 1, 1, 1);
	else m_stBltColor = *pColor;
}

void C_GraphWrapper::SetColor(S_FColor* pColor)
{
	//change draw color
	if (pColor == NULL) m_stDrawColor = S_FCOLORMAKE(1, 1, 1, 1);
	else m_stDrawColor = *pColor;
	SDL_SetRenderDrawColor(m_pRenderer, Uint8(m_stDrawColor.r * 255), Uint8(m_stDrawColor.g * 255), Uint8(m_stDrawColor.b * 255), Uint8(m_stDrawColor.a * 255));
}

void C_GraphWrapper::Line(int iX, int iY, int iX2, int iY2, float fWidth, bool bTransparent)
{
	if (bTransparent) SDL_SetRenderDrawBlendMode(m_pRenderer, SDL_BLENDMODE_BLEND);
	else SDL_SetRenderDrawBlendMode(m_pRenderer, SDL_BLENDMODE_NONE);
	SDL_RenderLine(m_pRenderer, (float)iX, (float)iY, (float)iX2, (float)iY2);
}

void C_GraphWrapper::Rect(S_Rect* pDstRect, bool bTransparent)
{
	if (bTransparent) SDL_SetRenderDrawBlendMode(m_pRenderer, SDL_BLENDMODE_BLEND);
	else SDL_SetRenderDrawBlendMode(m_pRenderer, SDL_BLENDMODE_NONE);
	if (pDstRect) {
		SDL_FRect r = { (float)pDstRect->x, (float)pDstRect->y, (float)pDstRect->width, (float)pDstRect->height };
		SDL_RenderFillRect(m_pRenderer, &r);
	}
	else SDL_RenderFillRect(m_pRenderer, NULL);
}

void C_GraphWrapper::Circle(int x, int y, int iRadius, bool bTransparent)
{
	SDL_FColor c = { m_stDrawColor.r, m_stDrawColor.g, m_stDrawColor.b, m_stDrawColor.a };
	SDL_Vertex v[29];
	int i = 0;
	int idx[3 * 28];
	v[0].color = c;
	v[0].position.x = (float)x;
	v[0].position.y = (float)y;
	v[0].tex_coord.x = v[0].tex_coord.y = 0.0f;
	for (float angle = (float)(2 * PI); angle >= 0.0f; angle -= (float)(2 * PI) / 28.0f) {
		v[i + 1].color = c;
		v[i + 1].position.x = (float)(x + iRadius * cos(angle));
		v[i + 1].position.y = (float)(y + iRadius * sin(angle));
		v[i + 1].tex_coord.x = v[0].tex_coord.y = 0.0f;
		idx[i * 3 + 0] = 0;
		idx[i * 3 + 1] = i + 1;
		idx[i * 3 + 2] = i + 2;
		i++;
	}
	idx[3 * 28 - 1] = 1;

	SDL_RenderGeometry(m_pRenderer, NULL, &v[0], 29, idx, 3 * 28);
}

void C_GraphWrapper::SetClippingRect(S_Rect* pRect)
{
	if (pRect) {
		SDL_Rect dst_r;
		dst_r.x = pRect->x;
		dst_r.y = pRect->y;
		dst_r.w = pRect->width;
		dst_r.h = pRect->height;

		SDL_SetRenderClipRect(m_pRenderer, &dst_r);
	}
	else {
		SDL_SetRenderClipRect(m_pRenderer, NULL);
	}
}


#include "targa.h"
bool C_GraphWrapper::SaveRenderedToTGA(const char* szFilename, S_Rect* pRect, S_Color* pTranspCol)
{
	bool bResult = false;

	//save image
	C_Image* pImageObj = GetRenderedAsImage(pRect, pTranspCol);
	if (pImageObj) {
		bResult = C_TargaImg::SaveCompressed(szFilename, pImageObj, false);
		delete pImageObj;
	}

	return bResult;
}

C_Image* C_GraphWrapper::GetRenderedAsImage(S_Rect* pRect, S_Color* pTranspCol)
{
	S_Rect stRect = { 0, 0, m_iWidth, m_iHeight }; //full area
	if (pRect) {
		if (pRect->x + pRect->width > m_iWidth || pRect->y + pRect->height > m_iHeight) return NULL;
		stRect = *pRect; //given area
		stRect.y = (m_iHeight - stRect.height) + stRect.y;
	}
	bool bUseTransparent = pTranspCol != NULL;

	//get image
	uint32_t iBytesNeeded = stRect.width * stRect.height * (bUseTransparent ? 4 : 3);
	uint8_t* pData = new uint8_t[iBytesNeeded]; //allocate memory for storing the image
	SDL_Rect r = { stRect.x, stRect.y, stRect.width, stRect.height };
	SDL_Surface *s = SDL_RenderReadPixels(m_pRenderer, &r);

	SDL_LockSurface(s);
	//process image
	C_Image* pImageObj = NULL;
	if (s->format == SDL_PIXELFORMAT_ARGB8888) pImageObj = new C_Image(stRect.width, stRect.height, bUseTransparent ? _BGRA8888 : _BGR888, pData);
	else if (s->format == SDL_PIXELFORMAT_ABGR8888) pImageObj = new C_Image(stRect.width, stRect.height, bUseTransparent ? _RGBA8888 : _RGB888, pData);
	if (pImageObj) {
		//copy image rect
		int x, y;
		int lineBytes, widthBytes, paddingBytes;
		AllPtrType pBuf, pBufSurface;
		pBufSurface.vptr = s->pixels;
		pImageObj->GetBufferMemory(&pBuf.u8ptr);
		pImageObj->GetLineSizeInfo(&widthBytes, &lineBytes, &paddingBytes);
		for (y = 0; y < stRect.height; y++) {
			if (bUseTransparent) {
				for (x = 0; x < stRect.width; x++) {
					pBuf.u32ptr[x] = pBufSurface.u32ptr[x];
				}
			} else {
				for (x = 0; x < stRect.width; x++) {
					pBuf.u8ptr[x*3+0] = pBufSurface.u8ptr[x*4+0];
					pBuf.u8ptr[x*3+1] = pBufSurface.u8ptr[x*4+1];
					pBuf.u8ptr[x*3+2] = pBufSurface.u8ptr[x*4+2];
				}
			}
			pBuf.u8ptr += lineBytes;
			pBufSurface.u8ptr += s->pitch;
		}
		//fix transparancy
		if (bUseTransparent) {
			pImageObj->GetBufferMemory(&pBuf.u8ptr);
			uint32_t iTransparentCol = pTranspCol->r | (pTranspCol->g << 8) | (pTranspCol->b << 16);
			//set alpha channel to 0 for all pixels in image that match iTransparentCol
			for (y = 0; y < stRect.height; y++) {
				for (x = 0; x < stRect.width; x++) {
					if ((*pBuf.u32ptr & 0x00ffffff) == iTransparentCol) *pBuf.u32ptr = 0x00000000;
					pBuf.u32ptr++;
				}
				*pBuf.u8ptr += paddingBytes;
			}
		}
		pImageObj->m_bUsermem = false; //make allocated memory belong to the object
	}
	else delete[] pData;
	SDL_UnlockSurface(s);
	SDL_DestroySurface(s);

	return pImageObj;
}
