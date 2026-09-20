// -[FMDatabase resultSetDidClose:] @ 0x100238ba4
void __cdecl -[FMDatabase resultSetDidClose:](FMDatabase *self, SEL a2, id a3)
{
  NSValue *v4; // x20

  v4 = objc_retainAutoreleasedReturnValue(+[NSValue valueWithNonretainedObject:](&OBJC_CLASS___NSValue, "valueWithNonretainedObject:", a3));
  -[NSMutableSet removeObject:](self->_openResultSets, "removeObject:", v4);
  objc_release(v4);
}
