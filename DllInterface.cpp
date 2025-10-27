#include "pch.h"

#include "AK/Wwise/SourceControl/ISourceControl.h"
#include "WWiseGit.h"

namespace
{
	// This is the ID of the plug-in. 
	// This ID must be changed if you use this sample as a template project

	// {D71E67A3-1026-4D40-8B3B-32505CB04CF8}
	static const GUID s_guidGitPluginID =
	{ 0xd71e67a3, 0x1026, 0x4d40, { 0x8b, 0x3b, 0x32, 0x50, 0x5c, 0xb0, 0x4c, 0xf8 } };

}

//
//  Exported functions
//

void __stdcall AkSourceControlGetPluginIDList(AK::Wwise::ISourceControl::PluginIDList& out_rPluginIDList)
{
	out_rPluginIDList.AddTail(s_guidGitPluginID);
}

void __stdcall AkSourceControlGetPluginInfo(const GUID& in_rguidPluginID, AK::Wwise::ISourceControl::PluginInfo& out_rPluginInfo)
{
	if(in_rguidPluginID == s_guidGitPluginID)
	{
		WWiseGit::GetPluginInfo(out_rPluginInfo);
	}
}

AK::Wwise::ISourceControl* __stdcall AkSourceControlCreatePlugin(const GUID& in_rguidPluginID)
{
	AK::Wwise::ISourceControl* pSourceControl = NULL;

	if(in_rguidPluginID == s_guidGitPluginID)
	{
		pSourceControl = new WWiseGit();
	}

	return pSourceControl;
}