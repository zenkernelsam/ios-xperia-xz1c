// -[DLWVmessBackend flushCiphertext] @ 0x1000ceef4 size=0x60
bool __cdecl -[DLWVmessBackend flushCiphertext](DLWVmessBackend *self, SEL a2)
{
  id v3; // x19
  bool v4; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend drainStreamOutput:](self, "drainStreamOutput:", 1));
  if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
    v4 = 0;
  else
    v4 = -[DLWVmessBackend writeCiphertext:](self, "writeCiphertext:", v3);
  objc_release(v3);
  return v4;
}