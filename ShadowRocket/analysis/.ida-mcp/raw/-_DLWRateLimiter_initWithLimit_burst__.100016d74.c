// -[DLWRateLimiter initWithLimit:burst:] @ 0x100016d74
DLWRateLimiter *__cdecl -[DLWRateLimiter initWithLimit:burst:](
        DLWRateLimiter *self,
        SEL a2,
        unsigned int a3,
        unsigned int a4)
{
  DLWRateLimiter *v6; // x0
  DLWRateLimiter *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWRateLimiter;
  v6 = -[DLWRateLimiter init](&v9, "init");
  v7 = v6;
  if ( v6 )
  {
    v6->_limit = a3;
    v6->_burst = a4;
    v6->_tokens = (double)a4;
    v6->_lastTime = sub_100016DE0();
  }
  return v7;
}
