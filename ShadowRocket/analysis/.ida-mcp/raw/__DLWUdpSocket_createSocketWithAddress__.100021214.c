// +[DLWUdpSocket createSocketWithAddress:] @ 0x100021214 size=0x8
int __cdecl +[DLWUdpSocket createSocketWithAddress:](id a1, SEL a2, id a3)
{
  return (unsigned int)objc_msgSend(a1, "createSocketWithAddress:toInterface:", a3, 0);
}