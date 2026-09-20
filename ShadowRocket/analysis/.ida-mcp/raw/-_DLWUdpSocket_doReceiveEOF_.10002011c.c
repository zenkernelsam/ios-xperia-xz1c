// -[DLWUdpSocket doReceiveEOF] @ 0x10002011c
void __cdecl -[DLWUdpSocket doReceiveEOF](DLWUdpSocket *self, SEL a2)
{
  -[DLWUdpSocket setBytesAvailable:](self, "setBytesAvailable:", 0);
  -[DLWUdpSocket closeWithReason:](self, "closeWithReason:", CFSTR("receive eof"));
}
