// -[DLWUdpSocket synchronouslySetDelegate:] @ 0x100020884
void __cdecl -[DLWUdpSocket synchronouslySetDelegate:](DLWUdpSocket *self, SEL a2, id a3)
{
  -[DLWUdpSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
