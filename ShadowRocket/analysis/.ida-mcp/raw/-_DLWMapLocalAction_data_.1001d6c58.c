// -[DLWMapLocalAction data] @ 0x1001d6c58
NSData *__cdecl -[DLWMapLocalAction data](DLWMapLocalAction *self, SEL a2)
{
  int dataType; // w8
  DLWMapLocalFile *file; // x0
  NSString *v4; // x20
  NSData *v5; // x19
  _QWORD *v6; // x0
  NSData *v7; // x0

  dataType = self->_dataType;
  if ( dataType == 4 )
  {
    v6 = (_QWORD *)sub_1000A52B4(self, a2);
    goto LABEL_8;
  }
  if ( dataType == 1 )
  {
    v6 = (_QWORD *)sub_1000A52A8(self, a2);
LABEL_8:
    v7 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v6[1], *v6));
LABEL_11:
    v5 = v7;
    return objc_autoreleaseReturnValue(v5);
  }
  if ( dataType )
  {
    v7 = objc_retain(self->_data);
    goto LABEL_11;
  }
  file = self->_file;
  if ( !file )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    goto LABEL_11;
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMapLocalFile path](file, "path"));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithContentsOfFile:options:error:](
           &OBJC_CLASS___NSData,
           "dataWithContentsOfFile:options:error:",
           v4,
           1,
           0));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
