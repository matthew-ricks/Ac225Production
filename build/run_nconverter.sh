for i in {1..10}; do
  echo "Running ./Nconverter with argument $i"
  ./Nconverter $i > /dev/null 2>&1
done