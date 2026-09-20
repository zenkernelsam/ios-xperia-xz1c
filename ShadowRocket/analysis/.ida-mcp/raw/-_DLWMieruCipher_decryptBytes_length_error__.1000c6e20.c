// -[DLWMieruCipher decryptBytes:length:error:] @ 0x1000c6e20
id __cdecl -[DLWMieruCipher decryptBytes:length:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        id *a5)
{
  return -[DLWMieruCipher decryptBytes:length:advanceState:error:](
           self,
           "decryptBytes:length:advanceState:error:",
           a3,
           a4,
           1,
           a5);
}
