// -[DLWLwipSocket lwipTcpDidConnectWithPcb:error:] @ 0x100014dc0
// local variable allocation has failed, the output may be wrong!
char __cdecl -[DLWLwipSocket lwipTcpDidConnectWithPcb:error:](DLWLwipSocket *self, SEL a2, tcp_pcb *a3, char a4)
{
  __int64 v4; // x20
  __int64 stateIndex; // x21
  id v7; // x20

  v4 = a4;
  if ( self->pcb4 != a3 && self->pcb6 != a3 )
  {
    if ( a3 )
      sub_10001040C(a3, 2);
    return -13;
  }
  if ( (self->flags & 2) != 0 )
  {
    -[DLWLwipSocket closePcb:](self, "closePcb:");
    return -13;
  }
  if ( a4 )
  {
    -[DLWLwipSocket closePcb:](self, "closePcb:");
    if ( *(_OWORD *)&self->pcb4 == 0 )
    {
      stateIndex = (unsigned int)self->stateIndex;
      v7 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket lwipErrorWithErrno:](self, "lwipErrorWithErrno:", v4));
      -[DLWLwipSocket didNotConnect:error:](self, "didNotConnect:error:", stateIndex, v7);
      objc_release(v7);
    }
  }
  else
  {
    -[DLWLwipSocket closeUnusedPcb:](self, "closeUnusedPcb:");
    -[DLWLwipSocket didConnect:](self, "didConnect:", (unsigned int)self->stateIndex);
  }
  return 0;
}
