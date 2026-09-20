// -[GCDAsyncSocket .cxx_destruct] @ 0x100221c74
void __cdecl -[GCDAsyncSocket .cxx_destruct](GCDAsyncSocket *self, SEL a2)
{
  objc_storeStrong(&self->userData, 0);
  objc_storeStrong((id *)&self->fragment, 0);
  objc_storeStrong((id *)&self->shadowtls, 0);
  objc_storeStrong((id *)&self->xtlsParser, 0);
  objc_storeStrong((id *)&self->sslPreBuffer, 0);
  objc_storeStrong((id *)&self->preBuffer, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->currentRead, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
  objc_storeStrong((id *)&self->readQueue, 0);
  objc_storeStrong((id *)&self->writeTimer, 0);
  objc_storeStrong((id *)&self->readTimer, 0);
  objc_storeStrong((id *)&self->writeSource, 0);
  objc_storeStrong((id *)&self->readSource, 0);
  objc_storeStrong((id *)&self->connectTimer, 0);
  objc_storeStrong((id *)&self->acceptUNSource, 0);
  objc_storeStrong((id *)&self->accept6Source, 0);
  objc_storeStrong((id *)&self->accept4Source, 0);
  objc_storeStrong((id *)&self->socketQueue, 0);
  objc_storeStrong((id *)&self->connectAddress, 0);
  objc_storeStrong((id *)&self->connectInterfaceUN, 0);
  objc_storeStrong((id *)&self->socketUrl, 0);
  objc_storeStrong((id *)&self->delegateQueue, 0);
  objc_destroyWeak((id *)&self->delegate);
}
