// -[GCDAsyncSocketPreBuffer swap:] @ 0x10022204c
void __cdecl -[GCDAsyncSocketPreBuffer swap:](GCDAsyncSocketPreBuffer *self, SEL a2, id a3)
{
  char *preBuffer; // x8
  unsigned __int64 preBufferSize; // x9
  unsigned __int64 v5; // x11
  __int128 v6; // q0

  preBuffer = self->preBuffer;
  preBufferSize = self->preBufferSize;
  v5 = *((_QWORD *)a3 + 2);
  self->preBuffer = (char *)*((_QWORD *)a3 + 1);
  self->preBufferSize = v5;
  v6 = *(_OWORD *)&self->readPointer;
  self->readPointer = (char *)*((_QWORD *)a3 + 3);
  self->writePointer = (char *)*((_QWORD *)a3 + 4);
  *((_QWORD *)a3 + 1) = preBuffer;
  *((_QWORD *)a3 + 2) = preBufferSize;
  *(_OWORD *)((char *)a3 + 24) = v6;
}
