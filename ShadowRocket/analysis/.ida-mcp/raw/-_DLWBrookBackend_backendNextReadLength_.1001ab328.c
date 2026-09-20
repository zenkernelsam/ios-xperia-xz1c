// -[DLWBrookBackend backendNextReadLength] @ 0x1001ab328 size=0x4c
unsigned __int64 __cdecl -[DLWBrookBackend backendNextReadLength](DLWBrookBackend *self, SEL a2)
{
  if ( (-[DLWBackend flags](self, "flags") & 4) == 0 || (-[DLWBackend flags](self, "flags") & 8) != 0 )
    return sub_10017B9A8(self->decryptor);
  else
    return 0;
}