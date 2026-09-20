// -[DLWChainSocket activeSocket] @ 0x100081ef4 size=0x68
DLWChainSocketTarget *__cdecl -[DLWChainSocket activeSocket](DLWChainSocket *self, SEL a2)
{
  DLWChainTransport *v3; // x19
  DLWChainTransport *v4; // x0
  DLWChainTransport *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  if ( -[DLWChainTransport isActive](v3, "isActive") )
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  else
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v5 = v4;
  objc_release(v3);
  return (DLWChainSocketTarget *)objc_autoreleaseReturnValue(v5);
}