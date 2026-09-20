// -[DLWProxyStream closeLogHandle] @ 0x1001924b0
void __cdecl -[DLWProxyStream closeLogHandle](DLWProxyStream *self, SEL a2)
{
  NSFileHandle *v3; // x20
  NSFileHandle *v4; // x20
  NSFileHandle *v5; // x20
  NSNotificationCenter *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream logHandle](self, "logHandle"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream logHandle](self, "logHandle"));
    -[NSFileHandle setReadabilityHandler:](v4, "setReadabilityHandler:", 0);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream logHandle](self, "logHandle"));
    -[NSFileHandle closeFile](v5, "closeFile");
    objc_release(v5);
    -[DLWProxyStream setLogHandle:](self, "setLogHandle:", 0);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x100) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
      -[NSNotificationCenter removeObserver:](v6, "removeObserver:", self);
      objc_release(v6);
    }
  }
}
