// -[DLWTcpStream appendRemainBytes:length:] @ 0x100183ac8
void __cdecl -[DLWTcpStream appendRemainBytes:length:](DLWTcpStream *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  NSMutableData *v7; // x22
  NSMutableData *v8; // x22

  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", a3, a4);
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", a3, a4));
    -[DLWTcpStream setRemainWriteData:](self, "setRemainWriteData:", v8);
  }
  objc_release(v8);
}
