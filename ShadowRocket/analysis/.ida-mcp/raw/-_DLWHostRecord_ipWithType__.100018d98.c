// -[DLWHostRecord ipWithType:] @ 0x100018d98
id __cdecl -[DLWHostRecord ipWithType:](DLWHostRecord *self, SEL a2, unsigned __int16 a3)
{
  __int64 v3; // x8
  id v4; // x0
  void *v5; // x19
  void *v6; // x0
  void *v7; // x20

  v3 = 16;
  if ( a3 == 1 )
    v3 = 8;
  v4 = objc_retain(*(id *)((char *)&self->super.isa + v3));
  v5 = v4;
  if ( v4 )
  {
    if ( objc_msgSend(v4, "count") == (void *)1 )
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "firstObject"));
    else
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectAtIndexedSubscript:", arc4random_uniform((uint32_t)objc_msgSend(v5, "count"))));
    v7 = v6;
  }
  else
  {
    v7 = 0;
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
