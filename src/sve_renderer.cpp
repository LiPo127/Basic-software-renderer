#include "sve_renderer.hpp"

void FillTriangle (SDL_Renderer *renderer, triangle tri, vec3d color) {
  //make input in a format sdl3 can use
  SDL_Vertex vert[3];
  vert[0].position.x = tri.p[0].x;
  vert[0].position.y = tri.p[0].y;
  vert[0].color.r = color.x;
  vert[0].color.g = color.y;
  vert[0].color.b = color.z;
  vert[0].color.a = color.w;

  vert[1].position.x = tri.p[1].x;
  vert[1].position.y = tri.p[1].y;
  vert[1].color.r = color.x;
  vert[1].color.g = color.y;
  vert[1].color.b = color.z;
  vert[1].color.a = color.w;

  vert[2].position.x = tri.p[2].x;
  vert[2].position.y = tri.p[2].y;
  vert[2].color.r = color.x;
  vert[2].color.g = color.y;
  vert[2].color.b = color.z;
  vert[2].color.a = color.w;
  SDL_RenderGeometry(renderer, nullptr, vert, 3, nullptr, 0);
}

void DrawTriangleWire (SDL_Renderer *renderer, triangle tri, vec3d color) {
	SDL_SetRenderDrawColor(renderer, color.x, color.y, color.z, SDL_ALPHA_OPAQUE);
	SDL_RenderLine(renderer, tri.p[0].x, tri.p[0].y, tri.p[1].x, tri.p[1].y);
	SDL_RenderLine(renderer, tri.p[1].x, tri.p[1].y, tri.p[2].x, tri.p[2].y);
	SDL_RenderLine(renderer, tri.p[2].x, tri.p[2].y, tri.p[0].x, tri.p[0].y);
}

int Triangle_ClipAgainstPlane(vec3d plane_p, vec3d plane_n, triangle &in_tri, triangle &out_tri1, triangle &out_tri2, bool debug) {
  // Make sure plane normal is indeed normal
  plane_n = Vector_Normalise(plane_n);

  // Return signed shortest distance from point to plane, plane normal must be
  // normalised
  auto dist = [&](vec3d &p) {
    vec3d n = Vector_Normalise(p);
    return (plane_n.x * p.x + plane_n.y * p.y + plane_n.z * p.z - Vector_DotProduct(plane_n, plane_p));
  };

  // Create two temporary storage arrays to classify points either side of plane
  // If distance sign is positive, point lies on "inside" of plane
  vec3d *inside_points[3];
  int nInsidePointCount = 0;
  vec3d *outside_points[3];
  int nOutsidePointCount = 0;

  // Get signed distance of each point in triangle to plane
  float d0 = dist(in_tri.p[0]);
  float d1 = dist(in_tri.p[1]);
  float d2 = dist(in_tri.p[2]);

  if (d0 >= 0) {
    inside_points[nInsidePointCount++] = &in_tri.p[0];
  } else {
    outside_points[nOutsidePointCount++] = &in_tri.p[0];
  }
  if (d1 >= 0) {
    inside_points[nInsidePointCount++] = &in_tri.p[1];
  } else {
    outside_points[nOutsidePointCount++] = &in_tri.p[1];
  }
  if (d2 >= 0) {
    inside_points[nInsidePointCount++] = &in_tri.p[2];
  } else {
    outside_points[nOutsidePointCount++] = &in_tri.p[2];
  }

  // Now classify triangle points, and break the input triangle into
  // smaller output triangles if required. There are four possible
  // outcomes...

  if (nInsidePointCount == 0) {
    // All points lie on the outside of plane, so clip whole triangle
    // It ceases to exist

    return 0; // No returned triangles are valid
  }

  if (nInsidePointCount == 3) {
    // All points lie on the inside of plane, so do nothing
    // and allow the triangle to simply pass through
    out_tri1 = in_tri;

    return 1; // Just the one returned original triangle is valid
  }

  if (nInsidePointCount == 1 && nOutsidePointCount == 2) {
    // Triangle should be clipped. As two points lie outside
    // the plane, the triangle simply becomes a smaller triangle

    // Copy appearance info to new triangle
    out_tri1.color = in_tri.color;
    
    if (debug) {
    out_tri1.color = {0,1,0,1};//in_tri.color;
    }

    // The inside point is valid, so keep that...
    out_tri1.p[0] = *inside_points[0];

    // but the two new points are at the locations where the
    // original sides of the triangle (lines) intersect with the plane
    out_tri1.p[1] = Vector_IntersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[0]);
    out_tri1.p[2] = Vector_IntersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[1]);

    return 1; // Return the newly formed single triangle
  }

  if (nInsidePointCount == 2 && nOutsidePointCount == 1) {
    // Triangle should be clipped. As two points lie inside the plane,
    // the clipped triangle becomes a "quad". Fortunately, we can
    // represent a quad with two new triangles

    // Copy appearance info to new triangles
    out_tri1.color = in_tri.color;
    out_tri2.color = in_tri.color;

    if (debug) {
    out_tri1.color = {1,0,0,1};//in_tri.color;
    out_tri2.color = {0,0,1,1};//in_tri.color;
    }
    // The first triangle consists of the two inside points and a new
    // point determined by the location where one side of the triangle
    // intersects with the plane
    out_tri1.p[0] = *inside_points[0];
    out_tri1.p[1] = *inside_points[1];
    out_tri1.p[2] = Vector_IntersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[0]);

    // The second triangle is composed of one of he inside points, a
    // new point determined by the intersection of the other side of the
    // triangle and the plane, and the newly created point above
    out_tri2.p[0] = *inside_points[1];
    out_tri2.p[1] = out_tri1.p[2];
    out_tri2.p[2] = Vector_IntersectPlane(plane_p, plane_n, *inside_points[1], *outside_points[0]);

    return 2; // Return two newly formed triangles which form a quad
  }
  return 0;
}
