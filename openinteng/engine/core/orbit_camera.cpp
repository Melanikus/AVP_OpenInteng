// orbit_camera.cpp: the sums of orbit_camera.h (a camera that goes round a point). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "orbit_camera.h"

#include <math.h>

namespace
{
	double const kPi = 3.14159265358979323846;
	double const kLeastNear = 1.0;      // a limit that isn't a finite number above 0 is taken as these
	double const kMostFar = 1.0e12;

	double Finite(double value, double otherwise)
	{
		return isfinite(value) ? value : otherwise;
	}

	double HeldTo(double value, double least, double most)
	{
		return value < least ? least : (value > most ? most : value);
	}
}

void host::OrbitCamera_Hold(OrbitCameraState *camera)
{
	if (!camera)
	{
		return;
	}

	camera->nearest = (isfinite(camera->nearest) && camera->nearest > 0.0) ? camera->nearest : kLeastNear;
	camera->farthest = (isfinite(camera->farthest) && camera->farthest > 0.0) ? camera->farthest : kMostFar;
	camera->nearest = camera->nearest > camera->farthest ? camera->farthest : camera->nearest;
	camera->distance = HeldTo(Finite(camera->distance, camera->farthest), camera->nearest, camera->farthest);
	camera->up = HeldTo(Finite(camera->up, 0.0), -kOrbitCameraMostUp, kOrbitCameraMostUp);

	// around: within one turn, 0 up to 2 pi
	double const around = fmod(Finite(camera->around, 0.0), 2.0 * kPi);

	camera->around = around < 0.0 ? around + 2.0 * kPi : around;

	for (int i = 0; i < 3; i++)
	{
		camera->centre[i] = Finite(camera->centre[i], 0.0);
		camera->glide[i] = Finite(camera->glide[i], 0.0);
	}
}

void host::OrbitCamera_Step(OrbitCameraState *camera, int zoom, double seconds, int turn4096, int look4096)
{
	if (!camera)
	{
		return;
	}

	double const time = HeldTo(Finite(seconds, 0.0), 0.0, 0.1);

	// the zoom: the distance times (or over) the same number every second the key is held, so it is as smooth near a moon as far out
	if (zoom != 0)
	{
		camera->distance *= pow(kOrbitCameraZoomASecond, (zoom < 0 ? -1.0 : 1.0) * time);
	}

	camera->around -= (double)turn4096 * kOrbitCameraTurnUnit;
	camera->up -= (double)look4096 * kOrbitCameraTurnUnit;

	// the glide: what is left of it shrinks, and under a millionth of the distance it is done
	double const left = exp(-kOrbitCameraGlideASecond * time);
	double gone = 0.0;

	for (int i = 0; i < 3; i++)
	{
		camera->glide[i] *= left;
		gone += camera->glide[i] * camera->glide[i];
	}

	if (sqrt(gone) < camera->distance * 1.0e-6)
	{
		camera->glide[0] = camera->glide[1] = camera->glide[2] = 0.0;
	}

	OrbitCamera_Hold(camera);
}

void host::OrbitCamera_Aim(OrbitCameraState *camera, double const centre[3], bool glide)
{
	if (!camera || !centre)
	{
		return;
	}

	for (int i = 0; i < 3; i++)
	{
		double const to = Finite(centre[i], 0.0);

		// a glide: the view stays where it was this frame (the old centre and its glide), and slides from there to the new centre
		camera->glide[i] = glide ? camera->centre[i] + camera->glide[i] - to : camera->glide[i];
		camera->centre[i] = to;
	}

	OrbitCamera_Hold(camera);
}

void host::OrbitCamera_Seen(OrbitCameraState const &camera, double centreNow[3], double eye[3], int *turn, int *look)
{
	// the same sum as camera_orbit.cpp's: along the ground by cos(up), above it (y is down) by sin(up)
	double const across = camera.distance * cos(camera.up);

	for (int i = 0; i < 3; i++)
	{
		centreNow[i] = camera.centre[i] + camera.glide[i];
	}

	eye[0] = centreNow[0] + across * sin(camera.around);
	eye[1] = centreNow[1] - camera.distance * sin(camera.up);
	eye[2] = centreNow[2] - across * cos(camera.around);

	int const turnNow = (int)floor(camera.around * 4096.0 / (2.0 * kPi) + 0.5) % 4096;
	int const lookNow = (int)floor(camera.up * 4096.0 / (2.0 * kPi) + 0.5);

	*turn = turnNow < 0 ? turnNow + 4096 : turnNow;
	*look = lookNow > 1024 ? 1024 : (lookNow < -1024 ? -1024 : lookNow);
}
