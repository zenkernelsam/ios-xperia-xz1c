// -[DLWSnellBackend backendWriteFinal] @ 0x1000ea2d0 size=0x58
id __cdecl -[DLWSnellBackend backendWriteFinal](DLWSnellBackend *self, SEL a2)
{
  NSData *v3; // x20
  id v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSnellBackend backendWriteData:](self, "backendWriteData:", v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}