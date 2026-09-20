// -[DLWChainSocket ALPN] @ 0x100082194 size=0x44
id __cdecl -[DLWChainSocket ALPN](DLWChainSocket *self, SEL a2)
{
  DLWChainSocketTarget *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket activeSocket](self, "activeSocket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocketTarget ALPN](v2, "ALPN"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}