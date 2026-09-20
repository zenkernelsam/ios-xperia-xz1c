// -[DLWChainTransport muxLastForwardServer:] @ 0x10002b304
id __cdecl -[DLWChainTransport muxLastForwardServer:](DLWChainTransport *self, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x0
  id v5; // x20
  void *v6; // x21
  void *v7; // x22

  v3 = objc_retain(objc_retain(a3));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "muxForward"));
  v5 = v3;
  if ( v4 )
  {
    v6 = v4;
    v7 = v3;
    do
    {
      v5 = objc_retain(v6);
      objc_release(v7);
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "muxForward"));
      objc_release(v5);
      v7 = v5;
    }
    while ( v6 );
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
