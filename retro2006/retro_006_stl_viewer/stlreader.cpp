//------------------------------------------------------------------------------

#include <stdio.h>
#include <GL/gl.h>
#include "stlreader.h"

//------------------------------------------------------------------------------
//Public:

STLREADER::STLREADER():facet(0), facetnum(0)
{
}

STLREADER::~STLREADER()
{
   if(facet)
      delete [] facet;
}

bool STLREADER::ReadSTLFile(const char *filename)
{
   FILE *stlFile=fopen(filename, "rb");
   if(stlFile==0)
      return false;
   fseek(stlFile, 80, SEEK_SET);
   fread(&facetnum, 4, 1, stlFile);
   if(facet)
      delete [] facet;
   facet = new STLFACET[facetnum];
   for(int i=0; i<facetnum; i++)
   {
      fread(facet[i].Normal, 4, 3, stlFile);
      fread(facet[i].Ver1, 4, 3, stlFile);
      fread(facet[i].Ver2, 4, 3, stlFile);
      fread(facet[i].Ver3, 4, 3, stlFile);
      fseek(stlFile, ftell(stlFile)+2, SEEK_SET);
   }
   fclose(stlFile);
   return true;
}

void STLREADER::DrawObject()
{
   glBegin(GL_TRIANGLES);
      for(int i=0; i<facetnum; i++)
      {
         glNormal3fv(facet[i].Normal);
         glVertex3fv(facet[i].Ver1);
         glVertex3fv(facet[i].Ver2);
         glVertex3fv(facet[i].Ver3);
      }
   glEnd();

}

//------------------------------------------------------------------------------
