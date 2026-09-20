// +[DLWRelaySocket socketWithServer:socketId:delegate:queue:] @ 0x1000b206c size=0x10
DLWRelaySocket *__cdecl +[DLWRelaySocket socketWithServer:socketId:delegate:queue:](
        id a1,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  return (DLWRelaySocket *)objc_msgSend(a1, "socketWithServer:socketId:transport:delegate:queue:", a3, a4, 0, a5, a6);
}