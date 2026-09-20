// -[DLWLwipSocket lwipTcpError:] @ 0x100014d40
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWLwipSocket lwipTcpError:](DLWLwipSocket *self, SEL a2, char a3)
{
  __int64 v3; // x20
  tcp_pcb *pcb4; // x0
  tcp_pcb *pcb6; // x0
  id v7; // x20

  v3 = a3;
  if ( a3 == -13 )
  {
    self->pcb4 = 0;
    self->pcb6 = 0;
  }
  else
  {
    pcb4 = self->pcb4;
    if ( pcb4 )
    {
      sub_10001040C(pcb4, 0);
      self->pcb4 = 0;
    }
    pcb6 = self->pcb6;
    if ( pcb6 )
    {
      sub_10001040C(pcb6, 0);
      self->pcb6 = 0;
    }
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket lwipErrorWithErrno:](self, "lwipErrorWithErrno:", v3));
  -[DLWLwipSocket closeWithError:](self, "closeWithError:", v7);
  objc_release(v7);
}
