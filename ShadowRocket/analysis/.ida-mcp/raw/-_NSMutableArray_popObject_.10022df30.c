// -[NSMutableArray popObject] @ 0x10022df30
id __cdecl -[NSMutableArray popObject](NSMutableArray *self, SEL a2)
{
  void *v3; // x20

  if ( -[NSMutableArray count](self, "count") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndex:](self, "objectAtIndex:", 0));
    -[NSMutableArray removeObjectAtIndex:](self, "removeObjectAtIndex:", 0);
  }
  else
  {
    v3 = 0;
  }
  return objc_autoreleaseReturnValue(v3);
}
