#include <mc/deps/audio/ServerSoundHandle.h>

// The SDK suppresses the implicit copy constructor without exporting a body.
// The native handle is an eight-byte value with no destructor/owned resources.
// Default the declared copy operation instead of changing the by-value ABI of
// LevelRendererPlayer::playSound or discarding its optional server handle.
ServerSoundHandle::ServerSoundHandle(ServerSoundHandle const&) = default;
