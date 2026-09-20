// -[DLWAmneziaWGObfuscator junkSizeWithMessageType:] @ 0x10015314c
// local variable allocation has failed, the output may be wrong!
unsigned int __cdecl -[DLWAmneziaWGObfuscator junkSizeWithMessageType:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        unsigned int a3)
{
  signed __int64 v4; // x0

  v4 = -[DLWAmneziaWGObfuscator messageIndexWithMessageType:](self, "messageIndexWithMessageType:", *(_QWORD *)&a3);
  if ( v4 < 0 )
    return 0;
  else
    return self->msgTypeToJunkSize[v4];
}
