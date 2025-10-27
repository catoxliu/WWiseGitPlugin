// WWiseGitPlugin.h : main header file for the WWiseGitPlugin DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'pch.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CWWiseGitPluginApp
// See WWiseGitPlugin.cpp for the implementation of this class
//

class CWWiseGitPluginApp : public CWinApp
{
public:
	CWWiseGitPluginApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
