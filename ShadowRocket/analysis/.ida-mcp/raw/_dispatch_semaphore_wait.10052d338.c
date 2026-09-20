// _dispatch_semaphore_wait @ 0x10052d338
// attributes: thunk
intptr_t __cdecl dispatch_semaphore_wait(dispatch_semaphore_t dsema, dispatch_time_t timeout)
{
  return _dispatch_semaphore_wait(dsema, timeout);
}
