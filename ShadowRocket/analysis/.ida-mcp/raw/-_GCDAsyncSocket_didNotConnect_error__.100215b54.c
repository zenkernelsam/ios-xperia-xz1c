// -[GCDAsyncSocket didNotConnect:error:] @ 0x100215b54
void __cdecl -[GCDAsyncSocket didNotConnect:error:](GCDAsyncSocket *self, SEL a2, int a3, id a4)
{
  if ( self->stateIndex == a3 )
    -[GCDAsyncSocket closeWithError:](self, "closeWithError:", a4);
}
