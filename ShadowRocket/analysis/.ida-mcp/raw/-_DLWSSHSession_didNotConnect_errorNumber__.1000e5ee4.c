// -[DLWSSHSession didNotConnect:errorNumber:] @ 0x1000e5ee4 size=0xa4
void __cdecl -[DLWSSHSession didNotConnect:errorNumber:](DLWSSHSession *self, SEL a2, int a3, int a4)
{
  NSString *v5; // x20

  if ( self->stateIndex == a3 && (self->flags & 0x24) == 0x20 )
  {
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("connect error (%s)"),
             strerror(a4)));
    -[DLWSSHSession closeWithReason:](self, "closeWithReason:", v5);
    objc_release(v5);
  }
}