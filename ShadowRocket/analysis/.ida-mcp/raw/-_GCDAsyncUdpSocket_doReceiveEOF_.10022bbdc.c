// -[GCDAsyncUdpSocket doReceiveEOF] @ 0x10022bbdc
void __cdecl -[GCDAsyncUdpSocket doReceiveEOF](GCDAsyncUdpSocket *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket socketClosedError](self, "socketClosedError"));
  -[GCDAsyncUdpSocket closeWithError:](self, "closeWithError:", v3);
  objc_release(v3);
}
