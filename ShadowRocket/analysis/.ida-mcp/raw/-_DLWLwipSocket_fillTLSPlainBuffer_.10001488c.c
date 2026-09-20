// -[DLWLwipSocket fillTLSPlainBuffer] @ 0x10001488c
void __cdecl -[DLWLwipSocket fillTLSPlainBuffer](DLWLwipSocket *self, SEL a2)
{
  __int64 v3; // x20
  id v4; // x20
  __int64 v5; // [xsp+0h] [xbp-2030h] BYREF
  _BYTE v6[8192]; // [xsp+8h] [xbp-2028h] BYREF

  if ( self->opensslContext && (self->flags & 0x100) != 0 )
  {
    while ( 1 )
    {
      v5 = 0;
      v3 = OpenSSLRead(&self->opensslContext->var0, (__int64)v6, 0x2000, &v5);
      if ( v5 )
        -[NSMutableData appendBytes:length:](self->tlsPlainBuffer, "appendBytes:length:", v6);
      if ( (_DWORD)v3 )
        break;
      if ( !v5 )
        return;
    }
    if ( (_DWORD)v3 != -9803 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket tlsErrorWithStatus:](self, "tlsErrorWithStatus:", v3));
      -[DLWLwipSocket closeWithError:](self, "closeWithError:", v4);
      objc_release(v4);
    }
  }
}
