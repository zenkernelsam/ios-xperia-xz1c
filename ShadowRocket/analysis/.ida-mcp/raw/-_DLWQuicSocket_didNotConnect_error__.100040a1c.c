// -[DLWQuicSocket didNotConnect:error:] @ 0x100040a1c
void __cdecl -[DLWQuicSocket didNotConnect:error:](DLWQuicSocket *self, SEL a2, int a3, id a4)
{
  if ( self->stateIndex == a3 )
    -[DLWQuicSocket closeWithError:](self, "closeWithError:", a4);
}
