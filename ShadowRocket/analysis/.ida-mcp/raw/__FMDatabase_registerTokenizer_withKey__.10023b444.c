// +[FMDatabase registerTokenizer:withKey:] @ 0x10023b444
void __cdecl +[FMDatabase registerTokenizer:withKey:](id a1, SEL a2, id a3, id a4)
{
  __int64 v5; // x21
  id v6; // x19
  id v7; // x20

  v5 = qword_1008018C0;
  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  if ( v5 != -1 )
    sub_100521F48();
  objc_msgSend((id)qword_1008018B8, "setObject:forKey:", v7, v6);
  objc_release(v6);
  objc_release(v7);
}
