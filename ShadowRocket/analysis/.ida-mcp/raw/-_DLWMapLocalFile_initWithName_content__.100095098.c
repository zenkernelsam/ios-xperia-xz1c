// -[DLWMapLocalFile initWithName:content:] @ 0x100095098
DLWMapLocalFile *__cdecl -[DLWMapLocalFile initWithName:content:](DLWMapLocalFile *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  DLWMapLocalFile *v7; // x20
  NSString *v8; // x21

  v6 = objc_retain(a4);
  v7 = -[DLWMapLocalFile initWithName:](self, "initWithName:", a3);
  if ( v7 )
  {
    -[DLWMapLocalFile setSize:](v7, "setSize:", objc_msgSend(v6, "length"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMapLocalFile path](v7, "path"));
    objc_msgSend(v6, "writeToFile:atomically:encoding:error:", v8, 0, 4, 0);
    objc_release(v8);
  }
  objc_release(v6);
  return v7;
}
