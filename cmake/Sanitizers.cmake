if(NOT SCREENLINGO_SANITIZE)
  return()
endif()

if(MSVC)
  # MSVC has no UndefinedBehaviorSanitizer.
  add_compile_options(/fsanitize=address)
else()
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()
