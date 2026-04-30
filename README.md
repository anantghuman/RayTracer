Anant Ghuman, Tomin Chazhikat, Richard Shi

First build (or fully clean rebuild:                                                                                                                                                                                                                
  rm -rf build                    # nuke old build dir if it exists                                                                                  
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release                        
  cmake --build build -j                                                                                                                                  
                                                                                                                                                                                                                                      
  ./build/ray   