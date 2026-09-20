// -[DLWLwipSocket consumeIncomingBytesIntoBuffer:length:] @ 0x100012f84 size=0xe0
bool __cdecl -[DLWLwipSocket consumeIncomingBytesIntoBuffer:length:](
        DLWLwipSocket *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  bool v4; // w22
  unsigned __int64 v5; // x19
  char *v7; // x20
  pbuf *incomingPbufHead; // x23
  unsigned __int64 incomingPbufOffset; // x9
  size_t v10; // x24
  unsigned __int64 v11; // x8
  unsigned __int64 v12; // x9

  v4 = 0;
  if ( a3 )
  {
    v5 = a4;
    if ( a4 )
    {
      if ( self->incomingBytesAvailable >= a4 )
      {
        v7 = (char *)a3;
        do
        {
          incomingPbufHead = self->incomingPbufHead;
          v4 = incomingPbufHead != 0;
          if ( !incomingPbufHead )
            break;
          incomingPbufOffset = self->incomingPbufOffset;
          if ( v5 >= incomingPbufHead->var3 - incomingPbufOffset )
            v10 = incomingPbufHead->var3 - incomingPbufOffset;
          else
            v10 = v5;
          memcpy(v7, (char *)incomingPbufHead->var1 + incomingPbufOffset, v10);
          v11 = self->incomingPbufOffset + v10;
          v12 = self->incomingBytesAvailable - v10;
          self->incomingPbufOffset = v11;
          self->incomingBytesAvailable = v12;
          if ( v11 == incomingPbufHead->var3 )
          {
            self->incomingPbufHead = incomingPbufHead->var0;
            if ( self->incomingPbufTail == incomingPbufHead )
              self->incomingPbufTail = 0;
            incomingPbufHead->var0 = 0;
            pbuf_free(incomingPbufHead);
            self->incomingPbufOffset = 0;
          }
          v7 += v10;
          v5 -= v10;
        }
        while ( v5 );
      }
      else
      {
        return 0;
      }
    }
  }
  return v4;
}