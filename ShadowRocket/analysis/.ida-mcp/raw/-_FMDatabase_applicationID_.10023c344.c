// -[FMDatabase applicationID] @ 0x10023c344
unsigned int __cdecl -[FMDatabase applicationID](FMDatabase *self, SEL a2)
{
  id v2; // x19
  unsigned int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:](self, "executeQuery:", CFSTR("pragma application_id")));
  if ( (unsigned int)objc_msgSend(v2, "next") )
    v3 = (unsigned int)objc_msgSend(v2, "longLongIntForColumnIndex:", 0);
  else
    v3 = 0;
  objc_msgSend(v2, "close");
  objc_release(v2);
  return v3;
}
