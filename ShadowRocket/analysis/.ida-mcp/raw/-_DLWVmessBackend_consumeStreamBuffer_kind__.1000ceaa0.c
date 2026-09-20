// -[DLWVmessBackend consumeStreamBuffer:kind:] @ 0x1000ceaa0 size=0x34
void __cdecl -[DLWVmessBackend consumeStreamBuffer:kind:](
        DLWVmessBackend *self,
        SEL a2,
        const $093E5D1A38DEC3850E29D245A0AB4B39 *a3,
        int a4)
{
  if ( a3 && self->vless_stream )
  {
    if ( a3->var2 )
      VLESS_STREAM_consume_buf();
  }
}