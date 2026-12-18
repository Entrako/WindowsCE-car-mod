# Player tile switch (ARTSW)

Small helper for the home screen: tapping the music tile swaps its picture for a frame from the player's background video, and tapping again swaps it back. It watches the home screen's log for the `music_art` tap and draws an 83x83 picture (`art2.p8`) over the tile, only while the home screen is on top.

Build: `python3 ../../tools/mkpe.py ARTSW.EXE artsw.c CreateFileW ReadFile CloseHandle GetFileSize SetFilePointer FindWindowW IsWindowVisible WindowFromPoint CreateWindowExW RegisterClassW DefWindowProcW ShowWindow SetWindowPos GetDC ReleaseDC BeginPaint EndPaint CreateCompatibleDC CreateDIBSection SelectObject BitBlt PeekMessageW DispatchMessageW Sleep CreateMutexW GetLastError GetParent WriteFile`
