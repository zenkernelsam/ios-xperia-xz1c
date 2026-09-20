// -[GCDAsyncSocketPreBuffer reuse:] @ 0x100222078
void __cdecl -[GCDAsyncSocketPreBuffer reuse:](GCDAsyncSocketPreBuffer *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19

  v4 = objc_retain(a3);
  v5 = v4;
  if ( self->preBuffer && !*((_QWORD *)v4 + 1) && !-[GCDAsyncSocketPreBuffer availableBytes](self, "availableBytes") )
    -[GCDAsyncSocketPreBuffer swap:](self, "swap:", v5);
  objc_release(v5);
}
