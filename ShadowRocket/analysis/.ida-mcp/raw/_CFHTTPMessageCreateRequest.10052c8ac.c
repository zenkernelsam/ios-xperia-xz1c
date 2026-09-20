// _CFHTTPMessageCreateRequest @ 0x10052c8ac
// attributes: thunk
CFHTTPMessageRef __cdecl CFHTTPMessageCreateRequest(
        CFAllocatorRef alloc,
        CFStringRef requestMethod,
        CFURLRef url,
        CFStringRef httpVersion)
{
  return _CFHTTPMessageCreateRequest(alloc, requestMethod, url, httpVersion);
}
