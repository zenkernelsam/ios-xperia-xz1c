// -[NSDate commonFormatString] @ 0x100125d20
id __cdecl -[NSDate commonFormatString](NSDate *self, SEL a2)
{
  if ( qword_1008016B8 != -1 )
    sub_100521998(self, a2);
  return objc_msgSend((id)qword_1008016B0, "stringFromDate:", self);
}
