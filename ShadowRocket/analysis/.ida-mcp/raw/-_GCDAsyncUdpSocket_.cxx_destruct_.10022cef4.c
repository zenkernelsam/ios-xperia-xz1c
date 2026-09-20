// -[GCDAsyncUdpSocket .cxx_destruct] @ 0x10022cef4
void __cdecl -[GCDAsyncUdpSocket .cxx_destruct](GCDAsyncUdpSocket *self, SEL a2)
{
  objc_storeStrong(&self->userData, 0);
  objc_storeStrong((id *)&self->cachedConnectedHost, 0);
  objc_storeStrong((id *)&self->cachedConnectedAddress, 0);
  objc_storeStrong((id *)&self->cachedLocalHost6, 0);
  objc_storeStrong((id *)&self->cachedLocalAddress6, 0);
  objc_storeStrong((id *)&self->cachedLocalHost4, 0);
  objc_storeStrong((id *)&self->cachedLocalAddress4, 0);
  objc_storeStrong((id *)&self->sendQueue, 0);
  objc_storeStrong((id *)&self->currentSend, 0);
  objc_storeStrong((id *)&self->sendTimer, 0);
  objc_storeStrong((id *)&self->receive6Source, 0);
  objc_storeStrong((id *)&self->receive4Source, 0);
  objc_storeStrong((id *)&self->send6Source, 0);
  objc_storeStrong((id *)&self->send4Source, 0);
  objc_storeStrong((id *)&self->socketQueue, 0);
  objc_storeStrong((id *)&self->sendFilterQueue, 0);
  objc_storeStrong(&self->sendFilterBlock, 0);
  objc_storeStrong((id *)&self->receiveFilterQueue, 0);
  objc_storeStrong(&self->receiveFilterBlock, 0);
  objc_storeStrong((id *)&self->delegateQueue, 0);
  objc_destroyWeak(&self->delegate);
}
