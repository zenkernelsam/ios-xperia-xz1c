// -[NETunnelProvider debugMemoryDescription] @ 0x1001562fc size=0x9c
void __cdecl -[NETunnelProvider debugMemoryDescription](NETunnelProvider *self, SEL a2)
{
  DLWLogger *v2; // x19
  double v3; // d9

  if ( byte_100804E10 == 1 )
  {
    v2 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v3 = (float)(vcvts_n_f32_u64(sub_100161758(), 0xAu) * 0.00097656);
    -[DLWLogger log:format:](
      v2,
      "log:format:",
      3,
      CFSTR("system current memory used => %1.1f MB free => %1.1f MB"),
      *(_QWORD *)&v3,
      (float)(vcvts_n_f32_u64(sub_1001617AC(), 0xAu) * 0.00097656));
    objc_release(v2);
  }
}