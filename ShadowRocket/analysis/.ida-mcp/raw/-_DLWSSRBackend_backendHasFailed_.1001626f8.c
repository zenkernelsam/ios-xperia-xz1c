// -[DLWSSRBackend backendHasFailed] @ 0x1001626f8 size=0x38
bool __cdecl -[DLWSSRBackend backendHasFailed](DLWSSRBackend *self, SEL a2)
{
  _BOOL4 v3; // w0

  if ( (-[DLWBackend flags](self, "flags") & 0x2000) != 0 )
    return (-[DLWBackend flags](self, "flags") >> 12) & 1;
  else
    LOBYTE(v3) = 1;
  return v3;
}