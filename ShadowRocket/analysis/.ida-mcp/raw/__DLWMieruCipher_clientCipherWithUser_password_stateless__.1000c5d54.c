// +[DLWMieruCipher clientCipherWithUser:password:stateless:] @ 0x1000c5d54
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWMieruCipher clientCipherWithUser:password:stateless:](id a1, SEL a2, id a3, id a4, bool a5)
{
  return objc_msgSend(
           a1,
           "clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:",
           a3,
           a4,
           a5,
           0,
           0);
}
