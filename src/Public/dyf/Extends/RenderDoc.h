#pragma once

namespace dyf
{
	// Optional in-application RenderDoc bridge. It never starts RenderDoc or a
	// background service; it only talks to an API that was already injected into
	// this process by RenderDoc.
	class RenderDocCapture final
	{
	public:
		static bool Initialize();
		static bool IsAvailable();
		static bool TriggerNextFrame();
	};
}
