// fechoices.h: lists of named choices for the front end's tuning records. A list is written once
// as a macro of CHOICE(name, value) lines and used three times: as the text the record editor
// offers, as the table of names a record's text is looked up in, and as the matching values.
#ifndef FECHOICES_H
#define FECHOICES_H

#define FE_CHOICE_TEXT(name, value) #name ","
#define FE_CHOICE_NAME(name, value) #name,
#define FE_CHOICE_VALUE(name, value) value,

#define FE_NUM_ELEMENTS(array) (int)(sizeof(array) / sizeof(array[0]))

#endif
