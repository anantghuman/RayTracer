Our project proposal applies what we learned from creating the initial ray tracer in the first two projects in order to create a more realistic simulation of light. As of now, our goals are to shift from a single point as the camera to a disk or lens in order to better simulate a camera. We will also be allowing for glossy/reflective materials to scatter light as a cone rather than doing a perfect bounce, which assumes that reflective surfaces work similarly to a mirror. Our last big planned change is to implement soft shadows to better emulate objects only being partially covered by shadows. Doing these changes, we plan to fully implement the ray tracer from scratch. As of now, we have no plans to take any code from assignment 2, but that might change, so we don’t have to spend a lot of time making a way to ingest the actual renders, which strays away from the goal of the project and might take too long. We may also decide to add photon mapping if time permits, which involves shooting photons out as a map from the light sources and then checking how many photons landed near this point when a ray hits something to see how much light is actually hitting it.
With this project, we hope to learn how physically motivated changes to a ray tracer affect the realism of the final image as well as the computational tradeoffs involved. Specifically, we want to better understand how simulating a camera with a finite lens creates depth of field, how perturbing reflection rays can model glossy materials, and how sampling area lights can produce soft shadows. We also hope to learn more about balancing visual quality with rendering cost, since each of these features requires additional ray samples and introduces performance challenges. More broadly, this project will help us deepen our understanding of how mathematical models of light transport can be translated into practical rendering techniques.
The main artifact we intend to produce is a fully working ray tracer that supports depth of field, glossy reflections, and soft shadows, with the possibility of photon mapping if time allows. We also plan to produce a set of rendered images that demonstrate each feature individually and in combination, so that the visual impact of each addition can be clearly compared to a baseline ray tracer. Also, we expect to include sample scenes with different materials, lighting setups, and camera settings to show how these techniques affect realism. These results will serve both as a technical implementation and as a visual demonstration of the rendering concepts explored in the project.

Task List
Richard: Camera / Depth of Field
Implement the finite lens camera model instead of a pinhole camera
Add sampling over the lens/aperture to create depth of field
Tune focal plane and blur behavior
Help create comparison renders showing pinhole vs depth-of-field results
Anant: Materials / Glossy Reflections:
Implement glossy reflections by perturbing rays around the perfect reflection direction
Control roughness so materials range from mirror-like to blurry/brushed
Test reflective materials under different scene setups
Help produce renders comparing perfect mirrors vs glossy surfaces
Tomin: Lighting / Soft Shadows:
Replace point lights with area lights
Implement multiple shadow rays toward random points on the light source
Control sampling to create partial shadowing and penumbra effects
Help generate renders comparing hard shadows vs soft shadows