// -[GCDAsyncUdpSocket sendData:withTag:] @ 0x100229d60
void __cdecl -[GCDAsyncUdpSocket sendData:withTag:](GCDAsyncUdpSocket *self, SEL a2, id a3, signed __int64 a4)
{
  -[GCDAsyncUdpSocket sendData:withTimeout:tag:](self, "sendData:withTimeout:tag:", a3, a4, -1.0);
}
