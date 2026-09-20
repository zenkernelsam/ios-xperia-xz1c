// -[DLWURLSession _appDidBecomeActive] @ 0x10001e050 size=0x50
void __cdecl -[DLWURLSession _appDidBecomeActive](DLWURLSession *self, SEL a2)
{
  NSURLSession *ephemeralSession; // x0
  OS_dispatch_semaphore *lock; // x19
  NSURLSession *v5; // x20

  dispatch_semaphore_wait((dispatch_semaphore_t)self->_lock, 0xFFFFFFFFFFFFFFFFLL);
  ephemeralSession = self->_ephemeralSession;
  lock = self->_lock;
  v5 = objc_retain(ephemeralSession);
  dispatch_semaphore_signal((dispatch_semaphore_t)lock);
  -[NSURLSession flushWithCompletionHandler:](v5, "flushWithCompletionHandler:", &stru_100718DF0);
  objc_release(v5);
}