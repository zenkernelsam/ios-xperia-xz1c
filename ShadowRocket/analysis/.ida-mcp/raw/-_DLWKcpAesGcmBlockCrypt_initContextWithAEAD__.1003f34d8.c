// -[DLWKcpAesGcmBlockCrypt initContextWithAEAD:] @ 0x1003f34d8
bool __cdecl -[DLWKcpAesGcmBlockCrypt initContextWithAEAD:](
        DLWKcpAesGcmBlockCrypt *self,
        SEL a2,
        const evp_aead_st *a3)
{
  NSData *v6; // x21

  if ( self->_ctxInitialized )
    return 1;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](self, "derivedKey"));
  LODWORD(a3) = sub_10026544C(
                  &self->_ctx,
                  a3,
                  -[NSData bytes](objc_retainAutorelease(v6), "bytes"),
                  -[DLWKcpBlockCrypt keySize](self, "keySize"),
                  0,
                  0);
  objc_release(v6);
  if ( (_DWORD)a3 != 1 )
    return 0;
  self->_ctxInitialized = 1;
  return 1;
}
