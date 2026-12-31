#pragma once

// True when Nilo runs from a Microsoft Store package (MSIX). Then: launch at login is the
// startup task of the manifest (StartupStore), the hook lives under the profile, and the
// app doesn't check GitHub for updates (the Store does that).
namespace Packaged {
bool isPackaged();
}
