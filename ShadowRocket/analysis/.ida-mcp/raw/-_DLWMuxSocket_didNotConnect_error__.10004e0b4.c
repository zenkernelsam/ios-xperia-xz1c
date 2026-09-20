// -[DLWMuxSocket didNotConnect:error:] @ 0x10004e0b4
void __cdecl -[DLWMuxSocket didNotConnect:error:](DLWMuxSocket *self, SEL a2, int a3, id a4)
{
  if ( self->stateIndex == a3 )
    -[DLWMuxSocket closeWithError:](self, "closeWithError:", a4);
}
