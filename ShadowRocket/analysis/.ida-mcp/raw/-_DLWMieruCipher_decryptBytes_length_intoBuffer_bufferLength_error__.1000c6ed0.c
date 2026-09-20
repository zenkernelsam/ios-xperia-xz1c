// -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:error:] @ 0x1000c6ed0
bool __cdecl -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        void *a5,
        unsigned __int64 a6,
        id *a7)
{
  return -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:advanceState:error:](
           self,
           "decryptBytes:length:intoBuffer:bufferLength:advanceState:error:",
           a3,
           a4,
           a5,
           a6,
           1,
           a7);
}
