// -[FMDatabase extractSQL:argumentsList:intoString:arguments:] @ 0x100239668
void __cdecl -[FMDatabase extractSQL:argumentsList:intoString:arguments:](
        FMDatabase *self,
        SEL a2,
        id a3,
        char *a4,
        id a5,
        id a6)
{
  id v9; // x19
  id v10; // x20
  id v11; // x21
  void *v12; // x0
  unsigned __int64 v13; // x22
  __int64 v14; // x23
  unsigned __int64 i; // x28
  int v16; // w24
  void *v17; // x0
  unsigned __int64 v18; // x26
  char *v19; // x8
  NSNumber *v20; // x0
  double *v21; // x8
  NSNumber *v22; // x0
  unsigned int *v23; // x8
  unsigned int *v24; // x8
  unsigned int v25; // w0
  char *v26; // x8
  NSNumber *v27; // x0
  char *v28; // x8
  char *v29; // x8
  double v30; // d0
  char *v31; // x8
  id *v32; // x8
  unsigned int *v33; // x8
  NSNumber *v34; // x24
  __int64 v35; // x8
  char *v36; // x8
  unsigned __int16 *v37; // x8
  char *v38; // x8
  char *v39; // x8
  void *v40; // x0
  const __CFString *v41; // x2
  char *v42; // x8
  __int64 v43; // [xsp+0h] [xbp-60h]
  char *v44; // [xsp+8h] [xbp-58h]

  v9 = objc_retain(a3);
  v44 = a4;
  v10 = objc_retain(a5);
  v11 = objc_retain(a6);
  v12 = objc_msgSend(v9, "length");
  if ( v12 )
  {
    v13 = (unsigned __int64)v12;
    LODWORD(v14) = 0;
    for ( i = 0; i < v13; ++i )
    {
      v16 = v14;
      v17 = objc_msgSend(v9, "characterAtIndex:", i);
      v14 = (__int64)v17;
      if ( v16 != 37 )
      {
        if ( (_DWORD)v17 == 37 )
          continue;
        goto LABEL_60;
      }
      if ( (int)v17 <= 102 )
      {
        if ( (int)v17 > 98 )
        {
          switch ( (_DWORD)v17 )
          {
            case 'c':
              v33 = (unsigned int *)v44;
              v44 += 8;
              v22 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%c"), *v33));
LABEL_45:
              v34 = v22;
              if ( v22 )
                goto LABEL_46;
              break;
            case 'd':
              goto LABEL_27;
            case 'f':
              v21 = (double *)v44;
              v44 += 8;
              v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:", *v21));
              goto LABEL_45;
          }
        }
        else
        {
          switch ( (_DWORD)v17 )
          {
            case '@':
              v32 = (id *)v44;
              v44 += 8;
              v22 = (NSNumber *)objc_retain(*v32);
              goto LABEL_45;
            case 'D':
              goto LABEL_27;
            case 'U':
LABEL_30:
              v24 = (unsigned int *)v44;
              v44 += 8;
              v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", *v24));
              goto LABEL_45;
          }
        }
      }
      else if ( (int)v17 <= 107 )
      {
        switch ( (_DWORD)v17 )
        {
          case 'g':
            v29 = v44;
            v44 += 8;
            v30 = *(double *)v29;
            *(float *)&v30 = *(double *)v29;
            v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithFloat:](&OBJC_CLASS___NSNumber, "numberWithFloat:", v30));
            goto LABEL_45;
          case 'h':
            v18 = i + 1;
            if ( i + 1 >= v13 )
              goto LABEL_53;
            if ( (unsigned int)objc_msgSend(v9, "characterAtIndex:", i + 1) == 105 )
            {
              v31 = v44;
              v44 += 8;
              v20 = objc_retainAutoreleasedReturnValue(
                      +[NSNumber numberWithShort:](
                        &OBJC_CLASS___NSNumber,
                        "numberWithShort:",
                        (unsigned int)*(__int16 *)v31));
            }
            else
            {
              if ( (unsigned int)objc_msgSend(v9, "characterAtIndex:", i + 1) != 117 )
              {
LABEL_53:
                v35 = 104;
                goto LABEL_61;
              }
              v37 = (unsigned __int16 *)v44;
              v44 += 8;
              v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", *v37));
            }
LABEL_56:
            v34 = v20;
            i = v18;
LABEL_57:
            if ( v34 )
            {
LABEL_46:
              objc_msgSend(v10, "appendString:", CFSTR("?"));
              objc_msgSend(v11, "addObject:", v34);
              objc_release(v34);
              continue;
            }
            break;
          case 'i':
LABEL_27:
            v23 = (unsigned int *)v44;
            v44 += 8;
            v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", *v23));
            goto LABEL_45;
        }
      }
      else if ( (int)v17 > 114 )
      {
        if ( (_DWORD)v17 == 115 )
        {
          v28 = v44;
          v44 += 8;
          v22 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", *(_QWORD *)v28));
          goto LABEL_45;
        }
        if ( (_DWORD)v17 == 117 )
          goto LABEL_30;
      }
      else
      {
        if ( (_DWORD)v17 == 108 )
        {
          v18 = i + 1;
          if ( i + 1 >= v13 )
            goto LABEL_47;
          v25 = (unsigned int)objc_msgSend(v9, "characterAtIndex:", i + 1);
          if ( v25 == 100 )
          {
            v39 = v44;
            v44 += 8;
            v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLong:](&OBJC_CLASS___NSNumber, "numberWithLong:", *(_QWORD *)v39));
            goto LABEL_56;
          }
          if ( v25 == 117 )
          {
            v38 = v44;
            v44 += 8;
            v20 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithUnsignedLong:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithUnsignedLong:",
                      *(_QWORD *)v38));
            goto LABEL_56;
          }
          if ( v25 != 108 )
          {
LABEL_47:
            v35 = 108;
            goto LABEL_61;
          }
          i += 2LL;
          if ( i >= v13 )
            goto LABEL_68;
          if ( (unsigned int)objc_msgSend(v9, "characterAtIndex:", i) == 100 )
          {
            v26 = v44;
            v44 += 8;
            v27 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", *(_QWORD *)v26));
          }
          else
          {
            if ( (unsigned int)objc_msgSend(v9, "characterAtIndex:", i) != 117 )
            {
LABEL_68:
              v35 = 108;
              i = v18;
LABEL_61:
              v43 = v35;
              v40 = v10;
              v41 = CFSTR("%C");
LABEL_62:
              objc_msgSend(v40, "appendFormat:", v41, v43);
              continue;
            }
            v42 = v44;
            v44 += 8;
            v27 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithUnsignedLongLong:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithUnsignedLongLong:",
                      *(_QWORD *)v42));
          }
          v34 = v27;
          goto LABEL_57;
        }
        if ( (_DWORD)v17 == 113 )
        {
          v18 = i + 1;
          if ( i + 1 >= v13 )
            goto LABEL_50;
          if ( (unsigned int)objc_msgSend(v9, "characterAtIndex:", i + 1) == 105 )
          {
            v19 = v44;
            v44 += 8;
            v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", *(_QWORD *)v19));
          }
          else
          {
            if ( (unsigned int)objc_msgSend(v9, "characterAtIndex:", i + 1) != 117 )
            {
LABEL_50:
              v35 = 113;
              goto LABEL_61;
            }
            v36 = v44;
            v44 += 8;
            v20 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithUnsignedLongLong:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithUnsignedLongLong:",
                      *(_QWORD *)v36));
          }
          goto LABEL_56;
        }
      }
      if ( (_DWORD)v14 == 64 )
      {
        v40 = v10;
        v41 = CFSTR("NULL");
        goto LABEL_62;
      }
LABEL_60:
      v35 = v14;
      if ( (_DWORD)v14 )
        goto LABEL_61;
    }
  }
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
}
