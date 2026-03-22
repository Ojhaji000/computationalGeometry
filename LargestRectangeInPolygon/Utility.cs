using System.Text.RegularExpressions;
using NetTopologySuite.Geometries;
using NetTopologySuite;


namespace GeometricAlgorithms
{
    public class Utility
    {
        public static void PrintCoordinates(MyPolygon polygon)
        {
            string str = "polygon(";
            foreach (MyPoint vertex in polygon.Vertices)
            {
                str += $"({vertex.X}, {vertex.Y}), ";
            }
            str = str.Substring(0, str.Length - 2);
            str += ")";
            System.Console.WriteLine(str);
        }
        public static void PrintCoordinates(Rect rect)
        {
            string str = "polygon(";
            str += $"({rect.X},{rect.Y}), ";
            str += $"({rect.X + rect.Width},{rect.Y}), ";
            str += $"({rect.X + rect.Width},{rect.Y + rect.Height}), ";
            str += $"({rect.X},{rect.Y + rect.Height})) ";
            System.Console.WriteLine(str);
        }
        public static bool DoLinesIntersect(MyPoint p1, MyPoint q1, MyPoint p2, MyPoint q2)
        {
            double Orientation(MyPoint a, MyPoint b, MyPoint c)
            {
                double val = (b.Y - a.Y) * (c.X - b.X) - (b.X - a.X) * (c.Y - b.Y);
                if (val == 0) return 0;
                return (val > 0) ? 1 : 2;
            }

            double o1 = Orientation(p1, q1, p2);
            double o2 = Orientation(p1, q1, q2);
            double o3 = Orientation(p2, q2, p1);
            double o4 = Orientation(p2, q2, q1);

            if (o1 != o2 && o3 != o4) return true;
            return false;
        }
        public static bool IsPointInPolygon(MyPoint pt, List<MyPoint> polygon)
        {
            bool isInside = false;
            int j = polygon.Count - 1;

            for (int i = 0; i < polygon.Count; i++)
            {
                if ((polygon[i].Y < pt.Y && polygon[j].Y >= pt.Y || polygon[j].Y < pt.Y && polygon[i].Y >= pt.Y) &&
                    (polygon[i].X <= pt.X || polygon[j].X <= pt.X))
                {
                    double intersectX = polygon[i].X + (pt.Y - polygon[i].Y) / (polygon[j].Y - polygon[i].Y) * (polygon[j].X - polygon[i].X);
                    if (intersectX < pt.X)
                    {
                        isInside = !isInside;
                    }
                }
                j = i;
            }
            return isInside;
        }
        public static List<MyPoint> ProcessStringToVertices(string str)
        {
            var vertices = new List<MyPoint>();
            string normalized = Regex.Replace(str, "[A-Za-z]", "");
            normalized = Regex.Replace(normalized, @"[\\/]", "");
            normalized = Regex.Replace(normalized, @"\(\(", "(");

            var pattern = @"\(([^,]+),([^)]+)\)";
            var matches = Regex.Matches(normalized, pattern);

            foreach (Match match in matches)
            {
                string xStr = match.Groups[1].Value.Trim();
                string yStr = match.Groups[2].Value.Trim();

                if (double.TryParse(xStr, out double x) && double.TryParse(yStr, out double y))
                {
                    vertices.Add(new MyPoint(x, y));
                }
            }

            return vertices;
        }
        public static double GetMedianX(List<MyPoint> vertices)
        {
            if (vertices == null || vertices.Count == 0) return 0;
            var sorted = vertices.OrderBy(v => v.X).ToList();
            return sorted[sorted.Count / 2].X;
        }
        public static Rect GetMaxAreaRectangle(Rect r1, Rect r2, Rect r3)
        {
            Rect max = r1.Area > r2.Area ? r1 : r2;
            return max.Area > r3.Area ? max : r3;
        }
        public static (MyPolygon left, MyPolygon right) SplitPolygon(MyPolygon p, double splitX)
        {
            // 1. Convert our custom Polygon into an NTS Polygon
            var geometryFactory = NtsGeometryServices.Instance.CreateGeometryFactory();

            // NTS requires polygons to be explicitly "closed" (the last point must equal the first point)
            var coordinates = new List<Coordinate>();
            foreach (var pt in p.Vertices)
            {
                coordinates.Add(new Coordinate(pt.X, pt.Y));
            }
            if (!coordinates.First().Equals2D(coordinates.Last()))
            {
                coordinates.Add(coordinates.First().Copy());
            }

            var linearRing = geometryFactory.CreateLinearRing(coordinates.ToArray());
            var ntsPolygon = geometryFactory.CreatePolygon(linearRing);

            // 2. Figure out the extreme Top and Bottom of our current shape
            double minY = p.Vertices.Min(v => v.Y) - 10; // Pad it just to be safe
            double maxY = p.Vertices.Max(v => v.Y) + 10;
            double minX = p.Vertices.Min(v => v.X) - 10;
            double maxX = p.Vertices.Max(v => v.X) + 10;

            // 3. Create the Giant Left and Right "Cutting Boxes"
            var leftBoxCoords = new Coordinate[] {
                new Coordinate(minX, minY), new Coordinate(splitX, minY),
                new Coordinate(splitX, maxY), new Coordinate(minX, maxY),
                new Coordinate(minX, minY) // Close it
            };
            var leftBox = geometryFactory.CreatePolygon(leftBoxCoords);

            var rightBoxCoords = new Coordinate[] {
                new Coordinate(splitX, minY), new Coordinate(maxX, minY),
                new Coordinate(maxX, maxY), new Coordinate(splitX, maxY),
                new Coordinate(splitX, minY) // Close it
            };
            var rightBox = geometryFactory.CreatePolygon(rightBoxCoords);

            // 4. Perform the Boolean Intersections (This handles all the heavy math!)
            var rawLeftGeometry = ntsPolygon.Intersection(leftBox);
            var rawRightGeometry = ntsPolygon.Intersection(rightBox);

            // 5. Convert back to our custom classes
            MyPolygon newLeftHalf = ConvertNtsToMyPolygon(rawLeftGeometry);
            MyPolygon newRightHalf = ConvertNtsToMyPolygon(rawRightGeometry);

            return (newLeftHalf, newRightHalf);
        }

        // --- Helper to convert NTS geometry back to our simple list of points ---
        private static MyPolygon ConvertNtsToMyPolygon(Geometry ntsGeom)
        {
            var customPoly = new MyPolygon();

            // If the intersection resulted in nothing, return an empty polygon
            if (ntsGeom == null || ntsGeom.IsEmpty) return customPoly;

            // Extract the outer boundary coordinates
            Coordinate[] coords = ntsGeom.Coordinates;

            // Copy them into our format (skipping the duplicate closing point for our internal logic)
            for (int i = 0; i < coords.Length - 1; i++)
            {
                customPoly.Vertices.Add(new MyPoint { X = coords[i].X, Y = coords[i].Y });
            }

            return customPoly;
        }
        public static MyPoint ShootRay(MyPoint origin, double dx, double dy, MyPolygon p)
        {
            var geometryFactory = NtsGeometryServices.Instance.CreateGeometryFactory();

            // 1. Rebuild the NTS boundary of our polygon (to check collisions against)
            var coordinates = p.Vertices.Select(v => new Coordinate(v.X, v.Y)).ToList();
            if (!coordinates.First().Equals2D(coordinates.Last()))
            {
                coordinates.Add(coordinates.First().Copy());
            }
            var linearRing = geometryFactory.CreateLinearRing(coordinates.ToArray());
            var ntsPolygon = geometryFactory.CreatePolygon(linearRing);

            // We only want to test collisions against the outer boundary line
            var boundary = ntsPolygon.Boundary;

            // 2. Create the Ray (a really long line segment starting from the origin)
            double rayLength = 10000.0; // Arbitrarily large to guarantee it hits a wall
            var startCoord = new Coordinate(origin.X, origin.Y);
            var endCoord = new Coordinate(origin.X + (dx * rayLength), origin.Y + (dy * rayLength));

            var ray = geometryFactory.CreateLineString(new[] { startCoord, endCoord });

            // 3. Perform the Boolean Intersection!
            var intersection = boundary.Intersection(ray);

            // 4. Find the closest intersection point that ISN'T the origin itself
            Coordinate closestCoord = null;
            double minDistance = double.MaxValue;

            foreach (var coord in intersection.Coordinates)
            {
                double dist = startCoord.Distance(coord);

                // Epsilon check: Ignore the origin point itself (distance > 0.0001)
                if (dist > 0.0001 && dist < minDistance)
                {
                    minDistance = dist;
                    closestCoord = coord;
                }
            }

            if (closestCoord != null)
            {
                return new MyPoint { X = closestCoord.X, Y = closestCoord.Y };
            }

            return null; // Should only happen if the polygon isn't closed properly
        }
    }
}