// -[DLWTcpStream mitmSSLWriteWithBuffer:length:] @ 0x10017de64
int __cdecl -[DLWTcpStream mitmSSLWriteWithBuffer:length:](
        DLWTcpStream *self,
        SEL a2,
        const void *a3,
        unsigned __int64 *a4)
{
  if ( -[DLWTcpStream pcb](self, "pcb") )
  {
    -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", a3, *a4);
    return 0;
  }
  else
  {
    *a4 = 0;
    return -9806;
  }
}
