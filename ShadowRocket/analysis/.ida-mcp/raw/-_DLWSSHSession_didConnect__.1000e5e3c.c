// -[DLWSSHSession didConnect:] @ 0x1000e5e3c size=0xa8
void __cdecl -[DLWSSHSession didConnect:](DLWSSHSession *self, SEL a2, int a3)
{
  if ( self->stateIndex == a3 && (self->flags & 0x24) == 0x20 )
  {
    if ( fcntl(self->socketFD, 4, 4) == -1 )
      -[DLWSSHSession closeWithReason:](self, "closeWithReason:", CFSTR("error enabling non-blocking IO on socket"));
    else
      -[DLWSSHSession finishSocketConnect](self, "finishSocketConnect");
  }
}