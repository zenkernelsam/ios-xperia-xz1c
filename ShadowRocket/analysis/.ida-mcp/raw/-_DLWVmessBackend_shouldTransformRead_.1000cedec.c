// -[DLWVmessBackend shouldTransformRead] @ 0x1000cedec size=0x50
bool __cdecl -[DLWVmessBackend shouldTransformRead](DLWVmessBackend *self, SEL a2)
{
  if ( (-[DLWBackend flags](self, "flags") & 0x800000) == 0 )
    return 0;
  if ( self->vless_stream )
    return (unsigned int)VLESS_STREAM_is_direct_read() == 0;
  return 1;
}