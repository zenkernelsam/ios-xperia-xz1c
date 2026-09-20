// -[DLWLwipSocket didNotConnect:error:] @ 0x100010eac size=0x18
void __cdecl -[DLWLwipSocket didNotConnect:error:](DLWLwipSocket *self, SEL a2, int a3, id a4)
{
  if ( self->stateIndex == a3 )
    -[DLWLwipSocket closeWithError:](self, "closeWithError:", a4);
}