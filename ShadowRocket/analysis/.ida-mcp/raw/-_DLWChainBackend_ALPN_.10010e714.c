// -[DLWChainBackend ALPN] @ 0x10010e714 size=0x4c
id __cdecl -[DLWChainBackend ALPN](DLWChainBackend *self, SEL a2)
{
  unsigned int v3; // w0
  int *v4; // x8

  v3 = -[DLWBackend tlsWrap](self, "tlsWrap");
  v4 = &OBJC_IVAR___DLWChainBackend__forward;
  if ( v3 )
    v4 = &OBJC_IVAR___DLWChainBackend__backend;
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)((char *)&self->super.super.isa
                                                                                           + *v4), "ALPN")));
}