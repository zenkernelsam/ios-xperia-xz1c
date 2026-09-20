// -[DLWLogger logHandle] @ 0x1001573d8
id __cdecl -[DLWLogger logHandle](DLWLogger *self, SEL a2)
{
  return +[NSFileHandle fileHandleForReadingAtPath:](
           &OBJC_CLASS___NSFileHandle,
           "fileHandleForReadingAtPath:",
           self->_logFilePath);
}
