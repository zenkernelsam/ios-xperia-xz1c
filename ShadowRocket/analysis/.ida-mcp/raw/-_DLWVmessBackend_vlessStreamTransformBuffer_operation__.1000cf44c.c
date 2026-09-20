// -[DLWVmessBackend vlessStreamTransformBuffer:operation:] @ 0x1000cf44c size=0x50
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWVmessBackend vlessStreamTransformBuffer:operation:](
        DLWVmessBackend *self,
        SEL a2,
        wa_buf_s *a3,
        int a4)
{
  __int64 v4; // x4
  char *var4; // x2
  unsigned __int64 var2; // x3

  v4 = *(_QWORD *)&a4;
  var4 = a3->var4;
  var2 = a3->var2;
  a3->var2 = 0;
  if ( !-[DLWVmessBackend transformBytes:length:operation:appendToData:appendToBuffer:](
          self,
          "transformBytes:length:operation:appendToData:appendToBuffer:",
          var4,
          var2,
          v4,
          0,
          a3)
    || (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
  {
    a3->var2 = 0;
  }
}