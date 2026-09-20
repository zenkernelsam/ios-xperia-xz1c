// -[DLWChainTransport connectHost] @ 0x10002b1fc
NSString *__cdecl -[DLWChainTransport connectHost](DLWChainTransport *self, SEL a2)
{
  DLWServer *v3; // x19
  DLWBackend *v4; // x0
  DLWBackend *v5; // x20
  id v6; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport server](self, "server"));
  if ( -[DLWServer supportsL3](v3, "supportsL3") )
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  else
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport server](self, "server"));
  v5 = v4;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend finalHost](v4, "finalHost"));
  objc_release(v5);
  objc_release(v3);
  return (NSString *)objc_autoreleaseReturnValue(v6);
}
