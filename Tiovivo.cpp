/***************************************************
*	Tiovivo.cpp
*  
*	Entregable tiovivo con animacion en 3D
* 
***************************************************/
#define PROYECTO "Tiovivo"

#include <codebase.h>
#include <vector>

using namespace cb;
using namespace std;

static GLuint ejeCentral, ejeMotor;
static GLuint poste, tapaTecho;
static GLuint base, plataforma, engranajeGrande, engranajeMotor;

static float anguloPlataforma = 0;		   
static float anguloMotor = 0;             
static float tiempo = 0;                  
static const float T_ARRANQUE = 3.0f; 
static const float VELOCIDAD = 30.0f;      
static const float V_CAMARA = -10.0f;    
static const float RADIO_CAMARA = 9.0f;    
static const float T_ACEL = 15.0f;         
static float velocidadRel = 0;             
static int camaraActiva = 1;               
static const int CABALLO_POV = 0;      
static const float T_CAMARA = 45.0f;	  


vector<Vec3> puntosCircunferencia(float r, int n, float d = 0)
{
	vector<Vec3> puntos;
	for (float angulo = d; angulo < 2 * PI + d; angulo += 2 * PI / n) {
		puntos.push_back(Vec3(r * cosf(angulo), r * sinf(angulo), 0));
	}
	return puntos;
}

void aux(const vector<Vec3>& v1, Vec3 d1, const vector<Vec3>& v2, Vec3 d2, int n)
{
	glBegin(GL_QUAD_STRIP);
	for (auto i = 0; i <= n; i++) {
		glVertex3fv(v1[i % n] + d1);
		glVertex3fv(v2[i % n] + d2);
	}
	glEnd();
}

GLuint anillo(float diamExt, float diamInt, float grosor, float res = 20)
{
	int n = (int)res;
	vector<Vec3> puntosExt = puntosCircunferencia(diamExt / 2, n);
	vector<Vec3> puntosInt = puntosCircunferencia(diamInt / 2, n);
	Vec3 delante = Vec3(0, 0, grosor / 2);
	Vec3 detras = Vec3(0, 0, -(grosor / 2));

	GLuint id = glGenLists(1);
	glNewList(id, GL_COMPILE);
	aux(puntosExt, delante, puntosInt, delante, n);
	aux(puntosExt, detras, puntosInt, detras, n);
	aux(puntosExt, delante, puntosExt, detras, n);
	aux(puntosInt, delante, puntosInt, detras, n);
	glEndList();
	return id;
}

GLuint dientes(float ancho, float alto, float grosor)
{
	GLuint diente = glGenLists(1);
	glNewList(diente, GL_COMPILE);

	glBegin(GL_TRIANGLES);
	glVertex3f(0, -ancho / 2, grosor / 2);
	glVertex3f(0, ancho / 2, grosor / 2);
	glVertex3f(alto, 0, grosor / 2);

	glVertex3f(0, -ancho / 2, -grosor / 2);
	glVertex3f(0, ancho / 2, -grosor / 2);
	glVertex3f(alto, 0, -grosor / 2);
	glEnd();

	glBegin(GL_QUADS);
	glVertex3f(0, -ancho / 2, grosor / 2);
	glVertex3f(0, -ancho / 2, -grosor / 2);
	glVertex3f(alto, 0, -grosor / 2);
	glVertex3f(alto, 0, grosor / 2);

	glVertex3f(0, ancho / 2, grosor / 2);
	glVertex3f(0, ancho / 2, -grosor / 2);
	glVertex3f(alto, 0, -grosor / 2);
	glVertex3f(alto, 0, grosor / 2);
	glEnd();

	glEndList();
	return diente;
}

GLuint engranajeExterior(float diametroPrimitivo, float alturaDiente, float diametroEje,
	float grosor, unsigned int numeroDientes)
{
	float radioBase = diametroPrimitivo / 2 - alturaDiente / 2;
	float mediaApertura = PI / numeroDientes;
	float anchoDiente = 2.0f * radioBase * sinf(mediaApertura);
	float apotema = radioBase * cosf(mediaApertura);

	GLuint dienteId = dientes(anchoDiente, alturaDiente, grosor);
	GLuint anilloId = anillo(2 * radioBase, diametroEje, grosor, numeroDientes);

	GLuint id = glGenLists(1);
	glNewList(id, GL_COMPILE);
	glCallList(anilloId);

	float angulo = 360.0f / numeroDientes;
	for (unsigned int i = 0; i < numeroDientes; i++) {
		glPushMatrix();
		glRotatef(angulo * (i + 0.5f), 0, 0, 1);
		glTranslatef(apotema, 0, 0);
		glCallList(dienteId);
		glPopMatrix();
	}
	glEndList();
	return id;
}



// Dibuja una lista de dibujo en el plano XY tumbada en horizontal
void listaHorizontal(GLuint lista)
{
	glPushMatrix();
	glRotatef(-90, 1, 0, 0);         
	glCallList(lista);
	glPopMatrix();
}

// Dibuja un contorno en blanco sobre una lista
void listaConContorno(GLuint lista)
{
	// Relleno, empujado ligeramente hacia atras
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(1.0f, 1.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	listaHorizontal(lista);
	glDisable(GL_POLYGON_OFFSET_FILL);

	// Contorno blanco
	GLfloat colorActual[4];
	glGetFloatv(GL_CURRENT_COLOR, colorActual);   
	glColor3f(1, 1, 1);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	listaHorizontal(lista);

	// Restauramos el estado
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glColor4fv(colorActual);
}

// Cubo unidad deformado y colocado con centro (x,y,z) y dimensiones (sx,sy,sz)
void cajaEscalada(float x, float y, float z, float sx, float sy, float sz)
{
	glPushMatrix();
	glTranslatef(x, y, z);
	glScalef(sx, sy, sz);
	glutSolidCube(1.0);
	glPopMatrix();
}

// Caballo con el origen en el suelo, mirando a +Z
void caballo(float r, float g, float b)
{
	// Cuerpo
	glColor3f(r, g, b);
	cajaEscalada(0, 0.9f, 0, 0.4f, 0.4f, 0.9f);

	// Patas 
	glColor3f(r * 0.6f, g * 0.6f, b * 0.6f);
	cajaEscalada(0.12f, 0.45f, 0.3f, 0.1f, 0.5f, 0.1f);
	cajaEscalada(-0.12f, 0.45f, 0.3f, 0.1f, 0.5f, 0.1f);
	cajaEscalada(0.12f, 0.45f, -0.3f, 0.1f, 0.5f, 0.1f);
	cajaEscalada(-0.12f, 0.45f, -0.3f, 0.1f, 0.5f, 0.1f);

	// Cuello 
	glColor3f(r, g, b);
	glPushMatrix();
	glTranslatef(0, 1.25f, 0.5f);
	glRotatef(30, 1, 0, 0);
	cajaEscalada(0, 0, 0, 0.18f, 0.5f, 0.2f);
	glPopMatrix();

	// Cabeza 
	glPushMatrix();
	glTranslatef(0, 1.55f, 0.72f);
	glRotatef(30, 1, 0, 0);
	cajaEscalada(0, 0, 0, 0.18f, 0.2f, 0.4f);
	glPopMatrix();

	// Orejas 
	glColor3f(r * 0.6f, g * 0.6f, b * 0.6f);
	for (int lado = -1; lado <= 1; lado += 2) {
		glPushMatrix();
		glTranslatef(lado * 0.06f, 1.62f, 0.56f);
		glRotatef(-90, 1, 0, 0);          
		glutSolidCone(0.04, 0.12, 8, 1);
		glPopMatrix();
	}

	// Cresta
	glColor3f(0.1f, 0.1f, 0.1f);
	glPushMatrix();
	glTranslatef(0, 1.32f, 0.4f);
	glRotatef(30, 1, 0, 0);
	cajaEscalada(0, 0, 0, 0.06f, 0.55f, 0.1f);
	glPopMatrix();

	// Cola 
	glPushMatrix();
	glTranslatef(0, 1.0f, -0.45f);
	glRotatef(150, 1, 0, 0);
	glutSolidCone(0.07, 0.5, 8, 1);
	glPopMatrix();

	// Silla
	glColor3f(0.6f, 0.1f, 0.1f);
	cajaEscalada(0, 1.13f, 0, 0.42f, 0.06f, 0.35f);
	cajaEscalada(0, 1.2f, -0.15f, 0.42f, 0.2f, 0.06f);   
}



void init()
{
	glClearColor(0.6f, 0.8f, 1.0f, 1.0f);
	glEnable(GL_DEPTH_TEST);



	poste = anillo(0.16f, 0.01f, 2.375f, 12);   
	tapaTecho = anillo(4.8f, 1.2f, 0.3f, 60); 
	ejeCentral = anillo(0.24f, 0.01f, 3.1f, 24);
	ejeMotor = anillo(0.08f, 0.01f, 0.2f, 24);  
	base = anillo(5.0f, 0.01f, 0.2f, 60);
	plataforma = anillo(4.0f, 0.01f, 0.15f, 60);
	engranajeGrande = engranajeExterior(1.6f, 0.08f, 0.3f, 0.1f, 40);
	engranajeMotor = engranajeExterior(0.4f, 0.08f, 0.1f, 0.1f, 10);
}


// Funcion de atencion al evento idle
void onIdle()
{
	tiempo = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

	float t = tiempo - T_ARRANQUE;    
	camaraActiva = ((int)(tiempo / T_CAMARA)) % 3 + 1;

	if (t < 0) {
		anguloPlataforma = 0;
		velocidadRel = 0;
	}
	else if (t < T_ACEL) {
		velocidadRel = t / T_ACEL;
		anguloPlataforma = -0.5f * VELOCIDAD * t * t / T_ACEL;
	}
	else {
		velocidadRel = 1;
		anguloPlataforma = -(0.5f * VELOCIDAD * T_ACEL + VELOCIDAD * (t - T_ACEL));
	}

	anguloPlataforma = fmodf(anguloPlataforma, 360.0f);
	anguloMotor = -4.0f * anguloPlataforma;

	glutPostRedisplay();
}

// Altura del caballo i (para la camara en primera persona)
float subidaCaballo(int i)
{
	return 0.15f * velocidadRel * (1 + sinf(2.0f * (tiempo - T_ARRANQUE) + i * PI));
}

// Posicion del caballo (para la camara en primera persona)
void girarY(float grados, float& x, float& z)
{
	float r = grados * PI / 180.0f;
	float c = cosf(r), s = sinf(r);
	float nx = c * x + s * z;
	float nz = -s * x + c * z;
	x = nx;
	z = nz;
}

void colocarCamara()
{
	if (camaraActiva == 1) {
		// Orbital
		float a = (V_CAMARA * tiempo + 45.0f) * PI / 180.0f;
		float altura = 4.0f + 1.5f * sinf(0.3f * tiempo);
		gluLookAt(RADIO_CAMARA * cosf(a), altura, RADIO_CAMARA * sinf(a),
			0, 1.2f, 0,
			0, 1, 0);
	}
	else if (camaraActiva == 2) {
		// Primera persona sobre un caballo.
		float y0 = 0.625f + subidaCaballo(CABALLO_POV);
		float ojoX = 1.7f + 0.2f, ojoY = y0 + 1.75f, ojoZ = -0.35f - 0.1f;
		float miraX = 1.7f + 0.2f, miraY = y0 + 1.6f, miraZ = -0.35f + 6.0f;

		float giro = anguloPlataforma + CABALLO_POV * 45.0f;
		girarY(giro, ojoX, ojoZ);
		girarY(giro, miraX, miraZ);

		gluLookAt(ojoX, ojoY, ojoZ,
			miraX, miraY, miraZ,
			0, 1, 0);
	}
	else {
		// Engranajes
		float oscila = 1.0f * sinf(0.4f * tiempo);
		gluLookAt(3.2f, 0.36f, 2.0f + oscila,
			0.8f, 0.35f, 0,
			0, 1, 0);
	}
}




// Bombillas
void bombillas()
{
	static const float paleta[3][3] = {
		{ 1.0f, 0.2f, 0.2f },   // rojo
		{ 1.0f, 0.9f, 0.2f },   // amarillo
		{ 0.3f, 1.0f, 0.4f }    // verde
	};

	// Alterna el estado 2 veces por segundo tras el arranque
	int paso = (int)(tiempo * 2.0f);
	bool par = (paso % 2 == 0);

	for (int j = 0; j < 24; j++) {
		bool encendida = (tiempo > T_ARRANQUE) && ((j % 2 == 0) == par);
		float k = encendida ? 1.0f : 0.2f; 

		glColor3f(paleta[j % 3][0] * k, paleta[j % 3][1] * k, paleta[j % 3][2] * k);
		glPushMatrix();
		glRotatef(j * 15.0f, 0, 1, 0);
		glTranslatef(2.3f, 2.96f, 0);
		glutSolidSphere(0.07, 8, 8);
		glPopMatrix();
	}
}

// Remate
void remateTecho()
{
	// Mástil 
	glColor3f(0.85f, 0.85f, 0.85f);
	cajaEscalada(0, 3.45f, 0, 0.06f, 0.3f, 0.06f);

	// Esfera dorada
	glColor3f(1.0f, 0.8f, 0.0f);
	glPushMatrix();
	glTranslatef(0, 3.6f, 0); 
	glutSolidSphere(0.1f, 12, 12);
	glPopMatrix();
}


// Elementos fijos fuera del tiovivo (para tener una referencia visual)
void entorno()
{
	// Suelo
	glColor3f(0.25f, 0.55f, 0.25f);
	glBegin(GL_QUADS);
	glVertex3f(-25, -0.01f, -25);
	glVertex3f(-25, -0.01f, 25);
	glVertex3f(25, -0.01f, 25);
	glVertex3f(25, -0.01f, -25);
	glEnd();

	// Arboles
	for (int i = 0; i < 6; i++) {
		glPushMatrix();
		glRotatef(i * 60.0f + 20.0f, 0, 1, 0);
		glTranslatef(7.0f, 0, 0);

		glColor3f(0.4f, 0.25f, 0.1f);                 
		cajaEscalada(0, 0.6f, 0, 0.25f, 1.2f, 0.25f);

		glColor3f(0.1f, 0.45f, 0.15f);                
		glPushMatrix();
		glTranslatef(0, 1.0f, 0);
		glRotatef(-90, 1, 0, 0);
		glutSolidCone(0.7, 1.6, 12, 1);
		glPopMatrix();

		glPopMatrix();
	}

	

	glPopMatrix();
}


void display()
{

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	//Camara orbital inicialmente
	colocarCamara();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);


	// Parte fija
	// Base 
	glColor3f(0.35f, 0.35f, 0.35f);
	glPushMatrix();
	glTranslatef(0, 0.1f, 0);
	listaHorizontal(base);
	glPopMatrix();

	// Engranaje motor 
	glColor3f(0.9f, 0.2f, 0.2f);
	glPushMatrix();
	glTranslatef(1.0f, 0.35f, 0);
	glRotatef(18 + anguloMotor, 0, 1, 0);     
	listaConContorno(engranajeMotor);
	glPopMatrix();

	// Eje del motor
	glColor3f(0.2f, 0.2f, 0.2f);
	glPushMatrix();
	glTranslatef(1.0f, 0.3f, 0);
	listaHorizontal(ejeMotor);
	glPopMatrix();

	//Entorno
	entorno();

	//Parte giratoria
	glPushMatrix();
	glRotatef(anguloPlataforma, 0, 1, 0);

	// Engranaje grande
	glColor3f(0.9f, 0.75f, 0.1f);
	glPushMatrix();
	glTranslatef(0, 0.35f, 0);
	listaConContorno(engranajeGrande);
	glPopMatrix();

	// Plataforma
	glColor3f(0.1f, 0.3f, 0.8f);
	glPushMatrix();
	glTranslatef(0, 0.55f, 0);
	listaHorizontal(plataforma);
	glPopMatrix();

	// Eje central
	glColor3f(0.8f, 0.8f, 0.85f);
	glPushMatrix();
	glTranslatef(0, 1.75f, 0);
	listaHorizontal(ejeCentral);
	glPopMatrix();

	// Postes
	glColor3f(0.9f, 0.8f, 0.2f);
	for (int i = 0; i < 8; i++) {
		glPushMatrix();
		glRotatef(i * 45.0f, 0, 1, 0);
		glTranslatef(1.7f, 1.8125f, 0);   
		listaHorizontal(poste);
		glPopMatrix();
	}

	// Caballitos
	float colores[4][3] = {
		{ 0.95f, 0.95f, 0.95f },   // blanco
		{ 0.55f, 0.30f, 0.12f },   // marron
		{ 0.15f, 0.15f, 0.15f },   // negro
		{ 0.85f, 0.60f, 0.25f }    // marron claro
	};
	for (int i = 0; i < 8; i++) {
		glPushMatrix();
		glRotatef(i * 45.0f, 0, 1, 0);

		float subida = subidaCaballo(i);
		glTranslatef(1.7f, 0.625f + subida, 0);

		glTranslatef(0, 0, -0.35f);
		caballo(colores[i % 4][0], colores[i % 4][1], colores[i % 4][2]);
		glPopMatrix();
	}

	// Techo 
	glColor3f(0.1f, 0.3f, 0.8f);
	glPushMatrix();
	glTranslatef(0, 3.15f, 0);       
	listaHorizontal(tapaTecho);
	glPopMatrix();

	bombillas();
	remateTecho();

	glPopMatrix();

	glutSwapBuffers();
}

void reshape(GLint w, GLint h)
{
	if (h == 0) h = 1;
	glViewport(0, 0, w, h);
	float ra = float(w) / h;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(45, ra, 0.1, 50);
	glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(800, 600);
	glutInitWindowPosition(50, 50);
	glutCreateWindow(PROYECTO);

	init();

	glutIdleFunc(onIdle);
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutMainLoop();
}